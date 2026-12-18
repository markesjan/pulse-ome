/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  CommandMementoTest.cpp
 * @brief Headless GMock unit tests for Command and Memento patterns.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include <vector>

#include <gui/controller/DashboardController.hpp>
#include <gui/controller/commands/ChangeDepthCommand.hpp>
#include <gui/controller/commands/FeedControlCommand.hpp>
#include <gui/controller/commands/SetSpeedCommand.hpp>
#include <gui/ipc/IEngineProxy.hpp>
#include <gui/ipc/IFeedProxy.hpp>
#include <gui/view/render/headless/HeadlessRenderer.hpp>
#include <proto/Commands.hpp>
#include <proto/Events.hpp>

namespace pulse::gui::test {

namespace {

using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrictMock;

class MockEngineProxy : public IEngineProxy {
public:
    MOCK_METHOD(void, drainEvents, (std::vector<proto::EngineEvent> & outEvents), (override));
    MOCK_METHOD(bool, isConnected, (), (const, noexcept, override));
};

class MockFeedProxy : public IFeedProxy {
public:
    MOCK_METHOD(bool, sendCommand, (const proto::FeedCommand& command), (override));
    MOCK_METHOD(bool, isConnected, (), (const, noexcept, override));
};

} // namespace

TEST(CommandMementoTest, SetSpeedAndChangeDepthSupportFullUndoRedo) {
    auto mockFeed = std::make_unique<StrictMock<MockFeedProxy>>();
    auto* feedPtr = mockFeed.get();
    DashboardController controller{std::make_unique<NiceMock<MockEngineProxy>>(),
                                   std::move(mockFeed), std::make_unique<HeadlessRenderer>()};

    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 0.0);
    EXPECT_EQ(controller.model().config().depthLevels, 10U);

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::AllOf(
                    testing::Field(&proto::FeedCommand::action, proto::FeedAction::SetSpeed),
                    testing::Field(&proto::FeedCommand::speedMultiplier, testing::DoubleEq(2.5)))))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller.executeCommand(
        std::make_unique<SetSpeedCommand>(controller.model(), *feedPtr, 2.5)));
    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 2.5);
    EXPECT_TRUE(controller.history().canUndo());

    EXPECT_TRUE(
        controller.executeCommand(std::make_unique<ChangeDepthCommand>(controller.model(), 25)));
    EXPECT_EQ(controller.model().config().depthLevels, 25U);
    EXPECT_EQ(controller.history().undoCount(), 2U);

    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.model().config().depthLevels, 10U);
    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 2.5);

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::AllOf(
                    testing::Field(&proto::FeedCommand::action, proto::FeedAction::SetSpeed),
                    testing::Field(&proto::FeedCommand::speedMultiplier, testing::DoubleEq(0.0)))))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller.undo());
    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 0.0);
    EXPECT_FALSE(controller.history().canUndo());
    EXPECT_EQ(controller.history().redoCount(), 2U);

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::AllOf(
                    testing::Field(&proto::FeedCommand::action, proto::FeedAction::SetSpeed),
                    testing::Field(&proto::FeedCommand::speedMultiplier, testing::DoubleEq(2.5)))))
        .WillOnce(Return(true));

    EXPECT_TRUE(controller.redo());
    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 2.5);

    EXPECT_TRUE(controller.redo());
    EXPECT_EQ(controller.model().config().depthLevels, 25U);
    EXPECT_FALSE(controller.history().canRedo());
}

TEST(CommandMementoTest, NonUndoableCommandsDispatchToFeedProxy) {
    auto mockFeed = std::make_unique<StrictMock<MockFeedProxy>>();
    auto* feedPtr = mockFeed.get();
    DashboardController controller{std::make_unique<NiceMock<MockEngineProxy>>(),
                                   std::move(mockFeed), std::make_unique<HeadlessRenderer>()};

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::Field(&proto::FeedCommand::action, proto::FeedAction::Play)))
        .WillOnce(Return(true));
    EXPECT_TRUE(controller.executeCommand(
        std::make_unique<FeedControlCommand>(*feedPtr, proto::FeedAction::Play)));

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::Field(&proto::FeedCommand::action, proto::FeedAction::Step)))
        .WillOnce(Return(true));
    EXPECT_TRUE(controller.executeCommand(
        std::make_unique<FeedControlCommand>(*feedPtr, proto::FeedAction::Step)));

    EXPECT_FALSE(controller.history().canUndo());
}

TEST(CommandMementoTest, SetSpeedUndoRollsBackModelWhenSendFails) {
    auto mockFeed = std::make_unique<StrictMock<MockFeedProxy>>();
    auto* feedPtr = mockFeed.get();
    DashboardController controller{std::make_unique<NiceMock<MockEngineProxy>>(),
                                   std::move(mockFeed), std::make_unique<HeadlessRenderer>()};

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::AllOf(
                    testing::Field(&proto::FeedCommand::action, proto::FeedAction::SetSpeed),
                    testing::Field(&proto::FeedCommand::speedMultiplier, testing::DoubleEq(3.0)))))
        .WillOnce(Return(true));
    ASSERT_TRUE(controller.executeCommand(
        std::make_unique<SetSpeedCommand>(controller.model(), *feedPtr, 3.0)));
    ASSERT_DOUBLE_EQ(controller.model().config().speedMultiplier, 3.0);

    EXPECT_CALL(*feedPtr,
                sendCommand(testing::AllOf(
                    testing::Field(&proto::FeedCommand::action, proto::FeedAction::SetSpeed),
                    testing::Field(&proto::FeedCommand::speedMultiplier, testing::DoubleEq(0.0)))))
        .WillOnce(Return(false));

    EXPECT_FALSE(controller.undo());
    EXPECT_DOUBLE_EQ(controller.model().config().speedMultiplier, 3.0);
    EXPECT_TRUE(controller.history().canUndo());
}

} // namespace pulse::gui::test
