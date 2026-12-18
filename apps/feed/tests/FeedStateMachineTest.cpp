/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedStateMachineTest.cpp
 * @brief Unit tests for FeedController and playback finite state machine.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>

#include <bus/ChannelCapacities.hpp>
#include <bus/ITransportChannel.hpp>
#include <bus/inproc/InProcessChannelFactory.hpp>
#include <feed/FeedController.hpp>
#include <feed/IIngestionStrategy.hpp>
#include <feed/IPlaybackState.hpp>
#include <feed/sources/synthetic/SyntheticConfig.hpp>
#include <feed/sources/synthetic/SyntheticGeneratorStrategy.hpp>
#include <proto/Commands.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed::test {

namespace {

using ::testing::_;
using ::testing::DoAll;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SetArgReferee;

template <proto::Transportable T>
class MockTransportChannel : public bus::ITransportChannel<T> {
public:
    MOCK_METHOD(bool, tryPush, (const T& item), (noexcept, override));
    MOCK_METHOD(bool, push, (const T& item), (noexcept, override));
    MOCK_METHOD(bool, tryPop, (T & item), (noexcept, override));
    MOCK_METHOD(bool, pop, (T & item), (noexcept, override));
    MOCK_METHOD(void, close, (), (noexcept, override));
    MOCK_METHOD(bool, isClosed, (), (const, noexcept, override));
    MOCK_METHOD(std::size_t, size, (), (const, noexcept, override));
    MOCK_METHOD(std::size_t, capacity, (), (const, noexcept, override));
    MOCK_METHOD(bool, empty, (), (const, noexcept, override));
};

class MockIngestionStrategy : public IIngestionStrategy {
public:
    MOCK_METHOD(std::optional<proto::OrderMessage>, next, (), (override));
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(bool, isExhausted, (), (const, noexcept, override));
};

proto::OrderMessage makeOrder(proto::OrderId id, proto::Timestamp ts) noexcept {
    return proto::OrderMessage{
        .timestamp = ts,
        .orderId = id,
        .price = 10'000,
        .quantity = 10,
        .action = proto::OrderAction::New,
        .side = proto::Side::Buy,
    };
}

class FeedStateMachineTest : public testing::Test {
protected:
    NiceMock<MockIngestionStrategy>* strategyPtr{nullptr};
    NiceMock<MockTransportChannel<proto::OrderMessage>>* orderChPtr{nullptr};
    NiceMock<MockTransportChannel<proto::FeedCommand>>* cmdChPtr{nullptr};
    std::unique_ptr<FeedController> controller;

    void SetUp() override {
        auto strategy = std::make_unique<NiceMock<MockIngestionStrategy>>();
        auto orderCh = std::make_unique<NiceMock<MockTransportChannel<proto::OrderMessage>>>();
        auto cmdCh = std::make_unique<NiceMock<MockTransportChannel<proto::FeedCommand>>>();

        strategyPtr = strategy.get();
        orderChPtr = orderCh.get();
        cmdChPtr = cmdCh.get();

        ON_CALL(*orderChPtr, isClosed()).WillByDefault(Return(false));
        ON_CALL(*cmdChPtr, tryPop(_)).WillByDefault(Return(false));

        controller = std::make_unique<FeedController>(std::move(strategy), std::move(orderCh),
                                                      std::move(cmdCh));
    }
};

} // namespace

TEST(FeedControllerConstructionTest, RejectsNullDependencies) {
    auto makeStrategy = [] { return std::make_unique<NiceMock<MockIngestionStrategy>>(); };
    auto makeOrderCh = [] {
        return std::make_unique<NiceMock<MockTransportChannel<proto::OrderMessage>>>();
    };
    auto makeCmdCh = [] {
        return std::make_unique<NiceMock<MockTransportChannel<proto::FeedCommand>>>();
    };

    EXPECT_THROW((FeedController{nullptr, makeOrderCh(), makeCmdCh()}), std::invalid_argument);
    EXPECT_THROW((FeedController{makeStrategy(), nullptr, makeCmdCh()}), std::invalid_argument);
    EXPECT_THROW((FeedController{makeStrategy(), makeOrderCh(), nullptr}), std::invalid_argument);
}

TEST_F(FeedStateMachineTest, StartsStoppedAndIdleTickDoesNotEmit) {
    EXPECT_EQ(controller->status(), PlaybackStatus::Stopped);
    EXPECT_CALL(*strategyPtr, next()).Times(0);
    EXPECT_CALL(*orderChPtr, tryPush(_)).Times(0);

    EXPECT_FALSE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Stopped);
}

TEST_F(FeedStateMachineTest, StoppedToPlayingResetsAndEmitsViaCommandChannel) {
    const proto::FeedCommand playCmd{.action = proto::FeedAction::Play};
    const proto::OrderMessage msg = makeOrder(1, 1'000'000);

    EXPECT_CALL(*cmdChPtr, tryPop(_)).WillOnce(DoAll(SetArgReferee<0>(playCmd), Return(true)));
    EXPECT_CALL(*strategyPtr, reset()).Times(1);
    EXPECT_CALL(*strategyPtr, next()).WillOnce(Return(msg));
    EXPECT_CALL(*orderChPtr, tryPush(testing::Field(&proto::OrderMessage::orderId, 1ULL)))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);
}

TEST_F(FeedStateMachineTest, PlayingToPausedAndResumeDoesNotResetStrategy) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);

    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Pause});
    EXPECT_EQ(controller->status(), PlaybackStatus::Paused);

    EXPECT_CALL(*strategyPtr, next()).Times(0);
    EXPECT_FALSE(controller->tick());

    EXPECT_CALL(*strategyPtr, reset()).Times(0);
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);
}

TEST_F(FeedStateMachineTest, PausedToSteppingEmitsSingleMessageThenPauses) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Pause});
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Step});
    EXPECT_EQ(controller->status(), PlaybackStatus::Stepping);

    EXPECT_CALL(*strategyPtr, next()).WillOnce(Return(makeOrder(7, 2'000'000)));
    EXPECT_CALL(*orderChPtr, tryPush(testing::Field(&proto::OrderMessage::orderId, 7ULL)))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Paused);
}

TEST_F(FeedStateMachineTest, StoppedToSteppingResetsEmitsSingleMessageThenPauses) {
    EXPECT_CALL(*strategyPtr, reset()).Times(1);
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Step});
    EXPECT_EQ(controller->status(), PlaybackStatus::Stepping);

    EXPECT_CALL(*strategyPtr, next()).WillOnce(Return(makeOrder(3, 1'000)));
    EXPECT_CALL(*orderChPtr, tryPush(_)).WillOnce(Return(true));

    EXPECT_TRUE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Paused);
}

TEST_F(FeedStateMachineTest, StopFromPlayingResetsAndTransitionsToStopped) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});
    EXPECT_CALL(*strategyPtr, reset()).Times(1);

    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Stop});
    EXPECT_EQ(controller->status(), PlaybackStatus::Stopped);
}

TEST_F(FeedStateMachineTest, TransitionsToStoppedWhenSourceExhausted) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    EXPECT_CALL(*strategyPtr, next()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(*strategyPtr, isExhausted()).WillOnce(Return(true));

    EXPECT_FALSE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Stopped);
}

TEST_F(FeedStateMachineTest, StaysPlayingWhenLiveSourceTemporarilyEmpty) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    EXPECT_CALL(*strategyPtr, next()).WillOnce(Return(std::nullopt));
    EXPECT_CALL(*strategyPtr, isExhausted()).WillOnce(Return(false));

    EXPECT_FALSE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);
}

TEST_F(FeedStateMachineTest, BackpressureRetainsPendingMessageWithoutRepullingAndRetries) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    EXPECT_CALL(*strategyPtr, next()).Times(1).WillOnce(Return(makeOrder(42, 5'000'000)));
    EXPECT_CALL(*orderChPtr, tryPush(testing::Field(&proto::OrderMessage::orderId, 42ULL)))
        .WillOnce(Return(false))
        .WillOnce(Return(true));

    EXPECT_FALSE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);

    EXPECT_TRUE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Playing);
}

TEST_F(FeedStateMachineTest, TransitionsToStoppedWhenOrderChannelClosed) {
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    EXPECT_CALL(*orderChPtr, isClosed()).WillOnce(Return(true));
    EXPECT_FALSE(controller->tick());
    EXPECT_EQ(controller->status(), PlaybackStatus::Stopped);
}

TEST_F(FeedStateMachineTest, SetSpeedUpdatesMultiplierAndIgnoresInvalidValues) {
    controller->applyCommand(
        proto::FeedCommand{.action = proto::FeedAction::SetSpeed, .speedMultiplier = 4.0});
    EXPECT_DOUBLE_EQ(controller->speedMultiplier(), 4.0);

    controller->applyCommand(
        proto::FeedCommand{.action = proto::FeedAction::SetSpeed, .speedMultiplier = -1.0});
    EXPECT_DOUBLE_EQ(controller->speedMultiplier(), 4.0);
}

TEST_F(FeedStateMachineTest, PacingDelaysSubsequentMessageWithoutDropping) {
    controller->applyCommand(
        proto::FeedCommand{.action = proto::FeedAction::SetSpeed, .speedMultiplier = 1.0});
    controller->applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    EXPECT_CALL(*strategyPtr, next())
        .WillOnce(Return(makeOrder(1, 1'000'000)))
        .WillOnce(Return(makeOrder(2, 16'000'000)));
    EXPECT_CALL(*orderChPtr, tryPush(testing::Field(&proto::OrderMessage::orderId, 1ULL)))
        .WillOnce(Return(true));
    EXPECT_CALL(*orderChPtr, tryPush(testing::Field(&proto::OrderMessage::orderId, 2ULL)))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller->tick());
    EXPECT_FALSE(controller->tick());

    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_TRUE(controller->tick());
}

TEST(FeedControllerRunTest, RunProcessesInProcessChannelsAndExitsCleanlyOnStopToken) {
    const bus::InProcessChannelFactory<bus::DEFAULT_CHANNEL_CAPACITIES> factory;
    auto orderProducer = factory.createOrderChannel();
    auto cmdConsumer = factory.createCommandChannel();

    SyntheticConfig cfg;
    cfg.maxOrders = 50;
    auto strategy = std::make_unique<SyntheticGeneratorStrategy>(cfg);

    FeedController controller{std::move(strategy), std::move(orderProducer),
                              std::move(cmdConsumer)};
    controller.applyCommand(proto::FeedCommand{.action = proto::FeedAction::Play});

    std::stop_source stopSrc;
    std::jthread worker{[&controller, token = stopSrc.get_token()] { controller.run(token); }};

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (controller.status() != PlaybackStatus::Stopped &&
           std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

    EXPECT_EQ(controller.status(), PlaybackStatus::Stopped);
    stopSrc.request_stop();
}

} // namespace pulse::feed::test
