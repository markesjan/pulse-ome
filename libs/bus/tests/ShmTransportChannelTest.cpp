/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 */

#include <gtest/gtest.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <variant>

#include <bus/ITransportChannel.hpp>
#include <bus/LatencyChannelDecorator.hpp>
#include <bus/TimeoutChannelDecorator.hpp>
#include <bus/shm/SharedRingHeader.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <bus/shm/ShmTransportChannel.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::bus::test {

namespace {

std::string uniqueShmName(std::string_view tag) {
    static std::atomic<std::uint64_t> counter{0};
    const auto seq = counter.fetch_add(1, std::memory_order::relaxed);
    return std::format("/pulse_test_{}_{}_{}", tag, static_cast<long long>(::getpid()), seq);
}

} // namespace

TEST(ShmTransportChannelTest, RejectsInvalidSegmentNames) {
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = "", .mode = ShmOpenMode::Create})),
                 std::invalid_argument);
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = "no_slash", .mode = ShmOpenMode::Create})),
                 std::invalid_argument);
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = "/", .mode = ShmOpenMode::Create})),
                 std::invalid_argument);
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = "/a/b", .mode = ShmOpenMode::Create})),
                 std::invalid_argument);
}

TEST(ShmTransportChannelTest, AttachToMissingSegmentThrowsSystemError) {
    const auto shmName = uniqueShmName("missing");
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = shmName, .mode = ShmOpenMode::Attach})),
                 std::system_error);
}

TEST(ShmTransportChannelTest, CreateInitializesHeaderAndAttachValidatesAbi) {
    const auto shmName = uniqueShmName("header");
    ShmTransportChannel<int, 16> owner({.name = shmName, .mode = ShmOpenMode::Create});
    ShmTransportChannel<int, 16> client({.name = shmName, .mode = ShmOpenMode::Attach});

    EXPECT_EQ(owner.name(), shmName);
    EXPECT_EQ(owner.openMode(), ShmOpenMode::Create);
    EXPECT_EQ(client.openMode(), ShmOpenMode::Attach);
    EXPECT_EQ(owner.capacity(), 16U);
    EXPECT_EQ(client.capacity(), 16U);
    EXPECT_TRUE(client.empty());
    EXPECT_FALSE(client.isClosed());

    const auto& hdr = client.header();
    EXPECT_EQ(hdr.magic, SHM_MAGIC);
    EXPECT_EQ(hdr.version, SHM_PROTOCOL_VERSION);
    EXPECT_EQ(hdr.capacity, 16U);
    EXPECT_EQ(hdr.elementSize, sizeof(int));
    EXPECT_EQ(hdr.elementAlignment, alignof(int));
    EXPECT_EQ(client.engineState(), proto::EngineState::Running);
    EXPECT_GT(client.heartbeatCycles(), 0ULL);

    const proto::CpuCycles updatedHeartbeat = client.heartbeatCycles() + 1234ULL;
    owner.updateHeartbeat(updatedHeartbeat);
    EXPECT_EQ(client.heartbeatCycles(), updatedHeartbeat);

    owner.updateHeartbeat();
    EXPECT_GT(client.heartbeatCycles(), 0ULL);
}

TEST(ShmTransportChannelTest, AttachRejectsCapacityElementAndStateMismatches) {
    const auto shmName = uniqueShmName("mismatch");
    ShmTransportChannel<int, 8> owner({.name = shmName, .mode = ShmOpenMode::Create});

    EXPECT_THROW((ShmTransportChannel<int, 16>({.name = shmName, .mode = ShmOpenMode::Attach})),
                 std::runtime_error);
    EXPECT_THROW(
        (ShmTransportChannel<std::uint64_t, 8>({.name = shmName, .mode = ShmOpenMode::Attach})),
        std::runtime_error);

    owner.setEngineState(proto::EngineState::Stopping);
    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = shmName, .mode = ShmOpenMode::Attach})),
                 std::runtime_error);
}

TEST(ShmTransportChannelTest, FifoOrderingAndFullBoundaryAcrossOwnerAndClient) {
    const auto shmName = uniqueShmName("fifo");
    ShmTransportChannel<int, 4> owner({.name = shmName, .mode = ShmOpenMode::Create});
    ShmTransportChannel<int, 4> client({.name = shmName, .mode = ShmOpenMode::Attach});

    EXPECT_TRUE(client.tryPush(10));
    EXPECT_TRUE(client.tryPush(20));
    EXPECT_TRUE(client.tryPush(30));
    EXPECT_TRUE(client.tryPush(40));

    EXPECT_FALSE(owner.empty());
    EXPECT_EQ(owner.size(), 4U);
    EXPECT_FALSE(client.tryPush(50));

    int out = 0;
    EXPECT_TRUE(owner.tryPop(out));
    EXPECT_EQ(out, 10);
    EXPECT_TRUE(owner.tryPop(out));
    EXPECT_EQ(out, 20);
    EXPECT_TRUE(owner.tryPop(out));
    EXPECT_EQ(out, 30);
    EXPECT_TRUE(owner.tryPop(out));
    EXPECT_EQ(out, 40);

    EXPECT_TRUE(owner.empty());
    EXPECT_EQ(client.size(), 0U);
    EXPECT_FALSE(owner.tryPop(out));
}

TEST(ShmTransportChannelTest, CloseAndOwnerDestructionUnlinkAndAllowDrain) {
    const auto shmName = uniqueShmName("close");
    auto owner = std::make_unique<ShmTransportChannel<int, 8>>(
        ShmChannelConfig{.name = shmName, .mode = ShmOpenMode::Create});
    ShmTransportChannel<int, 8> client({.name = shmName, .mode = ShmOpenMode::Attach});

    ASSERT_TRUE(owner->tryPush(1));
    ASSERT_TRUE(owner->tryPush(2));
    ASSERT_TRUE(owner->tryPush(3));

    owner.reset();

    EXPECT_TRUE(client.isClosed());
    EXPECT_EQ(client.engineState(), proto::EngineState::Stopping);
    EXPECT_FALSE(client.tryPush(4));

    int value = 0;
    EXPECT_TRUE(client.pop(value));
    EXPECT_EQ(value, 1);
    EXPECT_TRUE(client.pop(value));
    EXPECT_EQ(value, 2);
    EXPECT_TRUE(client.pop(value));
    EXPECT_EQ(value, 3);
    EXPECT_FALSE(client.pop(value));
    EXPECT_TRUE(client.empty());

    EXPECT_THROW((ShmTransportChannel<int, 8>({.name = shmName, .mode = ShmOpenMode::Attach})),
                 std::system_error);
}

TEST(ShmTransportChannelTest, TransfersProtoTypesViaBaseInterface) {
    const auto orderShm = uniqueShmName("order");
    std::unique_ptr<ITransportChannel<proto::OrderMessage>> orderOwner =
        std::make_unique<ShmTransportChannel<proto::OrderMessage, 8>>(
            ShmChannelConfig{.name = orderShm, .mode = ShmOpenMode::Create});
    std::unique_ptr<ITransportChannel<proto::OrderMessage>> orderClient =
        std::make_unique<ShmTransportChannel<proto::OrderMessage, 8>>(
            ShmChannelConfig{.name = orderShm, .mode = ShmOpenMode::Attach});

    const proto::OrderMessage order{
        .timestamp = 123456789ULL,
        .orderId = 42ULL,
        .price = 15025ULL,
        .quantity = 100U,
        .action = proto::OrderAction::New,
        .side = proto::Side::Buy,
    };

    ASSERT_TRUE(orderClient->push(order));

    proto::OrderMessage outOrder{};
    ASSERT_TRUE(orderOwner->pop(outOrder));
    EXPECT_EQ(outOrder.timestamp, 123456789ULL);
    EXPECT_EQ(outOrder.orderId, 42ULL);
    EXPECT_EQ(outOrder.price, 15025ULL);
    EXPECT_EQ(outOrder.quantity, 100U);
    EXPECT_EQ(outOrder.action, proto::OrderAction::New);
    EXPECT_EQ(outOrder.side, proto::Side::Buy);

    const auto eventShm = uniqueShmName("event");
    std::unique_ptr<ITransportChannel<proto::EngineEvent>> eventOwner =
        std::make_unique<ShmTransportChannel<proto::EngineEvent, 8>>(
            ShmChannelConfig{.name = eventShm, .mode = ShmOpenMode::Create});
    std::unique_ptr<ITransportChannel<proto::EngineEvent>> eventClient =
        std::make_unique<ShmTransportChannel<proto::EngineEvent, 8>>(
            ShmChannelConfig{.name = eventShm, .mode = ShmOpenMode::Attach});

    const proto::EngineEvent event{proto::TradeEvent{
        .timestamp = 987654321ULL,
        .tradeId = 77ULL,
        .makerOrderId = 10ULL,
        .takerOrderId = 42ULL,
        .price = 15025ULL,
        .quantity = 50U,
        .takerSide = proto::Side::Buy,
    }};

    ASSERT_TRUE(eventOwner->push(event));

    proto::EngineEvent outEvent{};
    ASSERT_TRUE(eventClient->pop(outEvent));
    const auto* trade = std::get_if<proto::TradeEvent>(&outEvent);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->tradeId, 77ULL);
    EXPECT_EQ(trade->quantity, 50U);
}

TEST(ShmTransportChannelTest, MultiThreadedStressBetweenClientAndOwner) {
    constexpr std::size_t CAPACITY = 1024;
    constexpr std::uint64_t TOTAL_MESSAGES = 100'000ULL;
    const auto shmName = uniqueShmName("mt_stress");

    ShmTransportChannel<std::uint64_t, CAPACITY> owner(
        {.name = shmName, .mode = ShmOpenMode::Create});
    ShmTransportChannel<std::uint64_t, CAPACITY> client(
        {.name = shmName, .mode = ShmOpenMode::Attach});

    std::jthread producer([&]() {
        for (std::uint64_t i = 0; i < TOTAL_MESSAGES; ++i) {
            ASSERT_TRUE(client.push(i));
        }
        client.close();
    });

    std::uint64_t expected = 0;
    std::jthread consumer([&]() {
        std::uint64_t value = 0;
        while (owner.pop(value)) {
            EXPECT_EQ(value, expected);
            ++expected;
        }
    });

    producer.join();
    consumer.join();

    EXPECT_EQ(expected, TOTAL_MESSAGES);
    EXPECT_TRUE(owner.empty());
    EXPECT_TRUE(owner.isClosed());
}

TEST(ShmTransportChannelTest, CrossProcessForkIpcTransfer) {
    constexpr std::size_t CAPACITY = 512;
    constexpr std::uint64_t TOTAL_MESSAGES = 50'000ULL;
    const auto shmName = uniqueShmName("fork_ipc");

    ShmTransportChannel<std::uint64_t, CAPACITY> owner(
        {.name = shmName, .mode = ShmOpenMode::Create});

    const pid_t pid = ::fork();
    ASSERT_GE(pid, 0);

    if (pid == 0) {
        try {
            ShmTransportChannel<std::uint64_t, CAPACITY> childClient(
                {.name = shmName, .mode = ShmOpenMode::Attach});
            for (std::uint64_t i = 0; i < TOTAL_MESSAGES; ++i) {
                if (!childClient.push(i)) {
                    ::_exit(2);
                }
            }
            childClient.close();
            ::_exit(0);
        } catch (...) {
            ::_exit(1);
        }
    }

    std::uint64_t expected = 0;
    std::uint64_t value = 0;
    while (owner.pop(value)) {
        ASSERT_EQ(value, expected);
        ++expected;
    }

    int status = 0;
    ASSERT_EQ(::waitpid(pid, &status, 0), pid);
    ASSERT_TRUE(WIFEXITED(status));
    EXPECT_EQ(WEXITSTATUS(status), 0);
    EXPECT_EQ(expected, TOTAL_MESSAGES);
    EXPECT_TRUE(owner.empty());
}

TEST(ShmTransportChannelTest, ComposesWithLatencyAndTimeoutDecorators) {
    const auto shmName = uniqueShmName("decorate");
    auto ownerShm = std::make_unique<ShmTransportChannel<int, 2>>(
        ShmChannelConfig{.name = shmName, .mode = ShmOpenMode::Create});
    auto clientShm = std::make_unique<ShmTransportChannel<int, 2>>(
        ShmChannelConfig{.name = shmName, .mode = ShmOpenMode::Attach});

    auto clientTimeout = std::make_unique<TimeoutChannelDecorator<int>>(
        std::move(clientShm), std::chrono::milliseconds(3));
    auto* timeoutPtr = clientTimeout.get();
    LatencyChannelDecorator<int> decoratedClient(std::move(clientTimeout));

    ASSERT_TRUE(decoratedClient.push(11));
    ASSERT_TRUE(decoratedClient.push(22));
    EXPECT_FALSE(decoratedClient.push(33));

    EXPECT_EQ(timeoutPtr->pushTimeoutCount(), 1U);
    EXPECT_EQ(decoratedClient.pushStats().count, 2U);

    LatencyChannelDecorator<int> decoratedOwner(std::move(ownerShm));
    int value = 0;
    ASSERT_TRUE(decoratedOwner.pop(value));
    EXPECT_EQ(value, 11);
    ASSERT_TRUE(decoratedOwner.pop(value));
    EXPECT_EQ(value, 22);
    EXPECT_EQ(decoratedOwner.popStats().count, 2U);
}

} // namespace pulse::bus::test
