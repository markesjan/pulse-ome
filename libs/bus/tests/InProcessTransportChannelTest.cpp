/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 */

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>
#include <variant>

#include <bus/ITransportChannel.hpp>
#include <bus/inproc/InProcessTransportChannel.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::bus::test {

TEST(InProcessTransportChannelTest, InitialStateAndCapacity) {
    constexpr std::size_t CAPACITY = 16;
    std::unique_ptr<ITransportChannel<int>> channel =
        std::make_unique<InProcessTransportChannel<int, CAPACITY>>();

    EXPECT_TRUE(channel->empty());
    EXPECT_FALSE(channel->isClosed());
    EXPECT_EQ(channel->size(), 0U);
    EXPECT_EQ(channel->capacity(), CAPACITY);
}

TEST(InProcessTransportChannelTest, FifoOrderingAndFullBoundary) {
    constexpr std::size_t CAPACITY = 4;
    InProcessTransportChannel<int, CAPACITY> channel;

    EXPECT_TRUE(channel.tryPush(10));
    EXPECT_TRUE(channel.tryPush(20));
    EXPECT_TRUE(channel.tryPush(30));
    EXPECT_TRUE(channel.tryPush(40));

    EXPECT_FALSE(channel.empty());
    EXPECT_EQ(channel.size(), CAPACITY);
    EXPECT_FALSE(channel.tryPush(50));

    int outValue = 999;
    EXPECT_TRUE(channel.tryPop(outValue));
    EXPECT_EQ(outValue, 10);
    EXPECT_TRUE(channel.tryPop(outValue));
    EXPECT_EQ(outValue, 20);
    EXPECT_TRUE(channel.tryPop(outValue));
    EXPECT_EQ(outValue, 30);
    EXPECT_TRUE(channel.tryPop(outValue));
    EXPECT_EQ(outValue, 40);

    EXPECT_TRUE(channel.empty());
    EXPECT_EQ(channel.size(), 0U);

    outValue = 777;
    EXPECT_FALSE(channel.tryPop(outValue));
    EXPECT_EQ(outValue, 777);
}

TEST(InProcessTransportChannelTest, CloseRejectsPushAndDrainsRemainingItems) {
    InProcessTransportChannel<int, 8> channel;

    EXPECT_TRUE(channel.tryPush(1));
    EXPECT_TRUE(channel.tryPush(2));
    EXPECT_TRUE(channel.tryPush(3));

    channel.close();
    EXPECT_TRUE(channel.isClosed());

    EXPECT_FALSE(channel.tryPush(4));
    EXPECT_FALSE(channel.push(5));

    int value = 0;
    EXPECT_TRUE(channel.tryPop(value));
    EXPECT_EQ(value, 1);

    EXPECT_TRUE(channel.pop(value));
    EXPECT_EQ(value, 2);

    EXPECT_TRUE(channel.pop(value));
    EXPECT_EQ(value, 3);

    EXPECT_FALSE(channel.tryPop(value));
    EXPECT_FALSE(channel.pop(value));
    EXPECT_TRUE(channel.empty());
}

TEST(InProcessTransportChannelTest, CloseUnblocksBlockedProducer) {
    constexpr std::size_t CAPACITY = 4;
    InProcessTransportChannel<int, CAPACITY> channel;

    for (int i = 0; i < static_cast<int>(CAPACITY); ++i) {
        ASSERT_TRUE(channel.tryPush(i));
    }

    std::atomic<bool> producerStarted{false};
    bool pushResult = true;

    std::jthread producer([&]() {
        producerStarted.store(true, std::memory_order::release);
        pushResult = channel.push(42);
    });

    while (!producerStarted.load(std::memory_order::acquire)) {
        std::this_thread::yield();
    }
    std::this_thread::yield();

    channel.close();
    producer.join();

    EXPECT_FALSE(pushResult);
}

TEST(InProcessTransportChannelTest, CloseUnblocksBlockedConsumer) {
    InProcessTransportChannel<int, 4> channel;

    std::atomic<bool> consumerStarted{false};
    bool popResult = true;

    std::jthread consumer([&]() {
        int item = 0;
        consumerStarted.store(true, std::memory_order::release);
        popResult = channel.pop(item);
    });

    while (!consumerStarted.load(std::memory_order::acquire)) {
        std::this_thread::yield();
    }
    std::this_thread::yield();

    channel.close();
    consumer.join();

    EXPECT_FALSE(popResult);
}

TEST(InProcessTransportChannelTest, MultiThreadedStressAndDrainOnClose) {
    constexpr std::size_t CAPACITY = 1024;
    constexpr std::uint64_t TOTAL_MESSAGES = 500'000ULL;

    InProcessTransportChannel<std::uint64_t, CAPACITY> channel;

    std::jthread producer([&]() {
        for (std::uint64_t i = 0; i < TOTAL_MESSAGES; ++i) {
            ASSERT_TRUE(channel.push(i));
        }
        channel.close();
    });

    std::uint64_t expected = 0;
    std::jthread consumer([&]() {
        std::uint64_t value = 0;
        while (channel.pop(value)) {
            EXPECT_EQ(value, expected);
            ++expected;
        }
    });

    producer.join();
    consumer.join();

    EXPECT_EQ(expected, TOTAL_MESSAGES);
    EXPECT_TRUE(channel.empty());
    EXPECT_TRUE(channel.isClosed());
}

TEST(InProcessTransportChannelTest, TransfersProtoTypesViaBaseInterface) {
    std::unique_ptr<ITransportChannel<proto::OrderMessage>> orderChannel =
        std::make_unique<InProcessTransportChannel<proto::OrderMessage, 8>>();

    const proto::OrderMessage order{
        .timestamp = 123456789ULL,
        .orderId = 42ULL,
        .price = 15025ULL,
        .quantity = 100U,
        .action = proto::OrderAction::New,
        .side = proto::Side::Buy,
    };

    ASSERT_TRUE(orderChannel->push(order));

    proto::OrderMessage outOrder{};
    ASSERT_TRUE(orderChannel->pop(outOrder));
    EXPECT_EQ(outOrder.timestamp, 123456789ULL);
    EXPECT_EQ(outOrder.orderId, 42ULL);
    EXPECT_EQ(outOrder.price, 15025ULL);
    EXPECT_EQ(outOrder.quantity, 100U);
    EXPECT_EQ(outOrder.action, proto::OrderAction::New);
    EXPECT_EQ(outOrder.side, proto::Side::Buy);

    std::unique_ptr<ITransportChannel<proto::EngineEvent>> eventChannel =
        std::make_unique<InProcessTransportChannel<proto::EngineEvent, 8>>();

    const proto::EngineEvent event{proto::TradeEvent{
        .timestamp = 987654321ULL,
        .tradeId = 77ULL,
        .makerOrderId = 10ULL,
        .takerOrderId = 42ULL,
        .price = 15025ULL,
        .quantity = 50U,
        .takerSide = proto::Side::Buy,
    }};

    ASSERT_TRUE(eventChannel->push(event));

    proto::EngineEvent outEvent{};
    ASSERT_TRUE(eventChannel->pop(outEvent));
    const auto* trade = std::get_if<proto::TradeEvent>(&outEvent);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->tradeId, 77ULL);
    EXPECT_EQ(trade->quantity, 50U);
}

} // namespace pulse::bus::test
