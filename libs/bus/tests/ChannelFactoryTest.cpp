/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <sys/mman.h>

#include <cstdint>
#include <memory>
#include <system_error>
#include <thread>
#include <variant>

#include <bus/ChannelCapacities.hpp>
#include <bus/IChannelFactory.hpp>
#include <bus/ITransportChannel.hpp>
#include <bus/inproc/InProcessChannelFactory.hpp>
#include <bus/inproc/InProcessTransportChannel.hpp>
#include <bus/shm/ShmChannelFactory.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <proto/Commands.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::bus::test {

namespace {

using ::testing::Return;
using ::testing::StrictMock;

class MockChannelFactory : public IChannelFactory {
public:
    MOCK_METHOD(UPtrOrderChannel, createOrderChannel, (), (const, override));
    MOCK_METHOD(UPtrEventChannel, createEventChannel, (), (const, override));
    MOCK_METHOD(UPtrCommandChannel, createCommandChannel, (), (const, override));
};

proto::OrderMessage makeOrder(proto::OrderId orderId) noexcept {
    return proto::OrderMessage{
        .timestamp = orderId,
        .orderId = orderId,
        .price = 15000ULL,
        .quantity = 10U,
        .action = proto::OrderAction::New,
        .side = proto::Side::Buy,
    };
}

void verifyTransfer(ITransportChannel<proto::OrderMessage>& orderWriter,
                    ITransportChannel<proto::OrderMessage>& orderReader,
                    ITransportChannel<proto::EngineEvent>& eventWriter,
                    ITransportChannel<proto::EngineEvent>& eventReader,
                    ITransportChannel<proto::FeedCommand>& cmdWriter,
                    ITransportChannel<proto::FeedCommand>& cmdReader,
                    ChannelCapacities expectedCaps) {
    EXPECT_EQ(orderWriter.capacity(), expectedCaps.order);
    EXPECT_EQ(eventWriter.capacity(), expectedCaps.event);
    EXPECT_EQ(cmdWriter.capacity(), expectedCaps.command);

    const proto::OrderMessage order{
        .timestamp = 1001ULL,
        .orderId = 77ULL,
        .price = 15000ULL,
        .quantity = 25U,
        .action = proto::OrderAction::New,
        .side = proto::Side::Buy,
    };
    ASSERT_TRUE(orderWriter.tryPush(order));
    proto::OrderMessage outOrder{};
    ASSERT_TRUE(orderReader.tryPop(outOrder));
    EXPECT_EQ(outOrder.orderId, 77ULL);
    EXPECT_EQ(outOrder.price, 15000ULL);

    const proto::EngineEvent event{proto::TradeEvent{
        .timestamp = 2002ULL,
        .tradeId = 99ULL,
        .makerOrderId = 10ULL,
        .takerOrderId = 77ULL,
        .price = 15000ULL,
        .quantity = 25U,
        .takerSide = proto::Side::Buy,
    }};
    ASSERT_TRUE(eventWriter.tryPush(event));
    proto::EngineEvent outEvent{};
    ASSERT_TRUE(eventReader.tryPop(outEvent));
    const auto* trade = std::get_if<proto::TradeEvent>(&outEvent);
    ASSERT_NE(trade, nullptr);
    EXPECT_EQ(trade->tradeId, 99ULL);

    const proto::FeedCommand command{
        .action = proto::FeedAction::SetSpeed,
        .source = proto::FeedSource::Lobster,
        .speedMultiplier = 2.5,
    };
    ASSERT_TRUE(cmdWriter.tryPush(command));
    proto::FeedCommand outCommand{};
    ASSERT_TRUE(cmdReader.tryPop(outCommand));
    EXPECT_EQ(outCommand.action, proto::FeedAction::SetSpeed);
    EXPECT_EQ(outCommand.source, proto::FeedSource::Lobster);
    EXPECT_DOUBLE_EQ(outCommand.speedMultiplier, 2.5);
}

} // namespace

TEST(ChannelFactoryTest, InProcessFactoryCreatesAllThreeChannelTypes) {
    constexpr ChannelCapacities CAPS{.order = 16, .event = 32, .command = 8};
    const InProcessChannelFactory<CAPS> concreteFactory;
    const IChannelFactory& factory = concreteFactory;

    auto orderChannel = factory.createOrderChannel();
    auto eventChannel = factory.createEventChannel();
    auto cmdChannel = factory.createCommandChannel();

    ASSERT_NE(orderChannel, nullptr);
    ASSERT_NE(eventChannel, nullptr);
    ASSERT_NE(cmdChannel, nullptr);

    verifyTransfer(*orderChannel, *orderChannel, *eventChannel, *eventChannel, *cmdChannel,
                   *cmdChannel, CAPS);
}

TEST(ChannelFactoryTest, ShmFactoryCreatesAndAttachesCoherentChannelFamily) {
    constexpr ChannelCapacities CAPS{.order = 16, .event = 32, .command = 8};
    const ShmChannelFactory<CAPS> ownerConcrete(ShmOpenMode::Create, false);
    const ShmChannelFactory<CAPS> clientConcrete(ShmOpenMode::Attach);
    const IChannelFactory& ownerFactory = ownerConcrete;
    const IChannelFactory& clientFactory = clientConcrete;

    auto orderWriter = ownerFactory.createOrderChannel();
    auto eventWriter = ownerFactory.createEventChannel();
    auto cmdWriter = ownerFactory.createCommandChannel();

    auto orderReader = clientFactory.createOrderChannel();
    auto eventReader = clientFactory.createEventChannel();
    auto cmdReader = clientFactory.createCommandChannel();

    ASSERT_NE(orderWriter, nullptr);
    ASSERT_NE(eventWriter, nullptr);
    ASSERT_NE(cmdWriter, nullptr);
    ASSERT_NE(orderReader, nullptr);
    ASSERT_NE(eventReader, nullptr);
    ASSERT_NE(cmdReader, nullptr);

    verifyTransfer(*orderWriter, *orderReader, *eventWriter, *eventReader, *cmdWriter, *cmdReader,
                   CAPS);
}

TEST(ChannelFactoryTest, ShmAttachBeforeCreateThrowsSystemError) {
    ::shm_unlink(DEFAULT_INBOUND_SHM_NAME.data());
    ::shm_unlink(DEFAULT_OUTBOUND_SHM_NAME.data());
    ::shm_unlink(DEFAULT_FEED_CTRL_SHM_NAME.data());

    constexpr ChannelCapacities CAPS{.order = 8, .event = 8, .command = 8};
    const ShmChannelFactory<CAPS> factory(ShmOpenMode::Attach);

    EXPECT_THROW(factory.createOrderChannel(), std::system_error);
    EXPECT_THROW(factory.createEventChannel(), std::system_error);
    EXPECT_THROW(factory.createCommandChannel(), std::system_error);
}

TEST(ChannelFactoryTest, DefaultBusCapacitiesProvideExpectedChannelSizes) {
    const InProcessChannelFactory<DEFAULT_CHANNEL_CAPACITIES> factory;

    auto orderChannel = factory.createOrderChannel();
    auto eventChannel = factory.createEventChannel();
    auto cmdChannel = factory.createCommandChannel();

    EXPECT_EQ(orderChannel->capacity(), DEFAULT_CHANNEL_CAPACITIES.order);
    EXPECT_EQ(eventChannel->capacity(), DEFAULT_CHANNEL_CAPACITIES.event);
    EXPECT_EQ(cmdChannel->capacity(), DEFAULT_CHANNEL_CAPACITIES.command);
}

TEST(ChannelFactoryTest, MockFactorySupportsDependencyInjectionWithGMock) {
    StrictMock<MockChannelFactory> mockFactory;
    const IChannelFactory& factory = mockFactory;

    EXPECT_CALL(mockFactory, createOrderChannel())
        .WillOnce(Return(std::make_unique<InProcessTransportChannel<proto::OrderMessage, 8>>()));
    EXPECT_CALL(mockFactory, createEventChannel())
        .WillOnce(Return(std::make_unique<InProcessTransportChannel<proto::EngineEvent, 16>>()));
    EXPECT_CALL(mockFactory, createCommandChannel())
        .WillOnce(Return(std::make_unique<InProcessTransportChannel<proto::FeedCommand, 4>>()));

    auto orderChannel = factory.createOrderChannel();
    auto eventChannel = factory.createEventChannel();
    auto cmdChannel = factory.createCommandChannel();

    EXPECT_EQ(orderChannel->capacity(), 8U);
    EXPECT_EQ(eventChannel->capacity(), 16U);
    EXPECT_EQ(cmdChannel->capacity(), 4U);
}

TEST(ChannelFactoryTest, InProcessFactoryProducesThreadSafeChannelForMultiThreadedTransfer) {
    constexpr std::uint64_t TOTAL_MESSAGES = 100'000ULL;
    constexpr ChannelCapacities CAPS{.order = 1024, .event = 16, .command = 16};
    const InProcessChannelFactory<CAPS> concreteFactory;
    const IChannelFactory& factory = concreteFactory;

    auto orderChannel = factory.createOrderChannel();

    std::jthread producer([&]() {
        for (std::uint64_t i = 0; i < TOTAL_MESSAGES; ++i) {
            ASSERT_TRUE(orderChannel->push(makeOrder(i)));
        }
        orderChannel->close();
    });

    std::uint64_t expected = 0;
    std::jthread consumer([&]() {
        proto::OrderMessage msg{};
        while (orderChannel->pop(msg)) {
            EXPECT_EQ(msg.orderId, expected);
            ++expected;
        }
    });

    producer.join();
    consumer.join();

    EXPECT_EQ(expected, TOTAL_MESSAGES);
    EXPECT_TRUE(orderChannel->empty());
    EXPECT_TRUE(orderChannel->isClosed());
}

} // namespace pulse::bus::test
