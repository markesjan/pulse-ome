/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardControllerTest.cpp
 * @brief Headless GMock unit tests for MVC, Bridge, and Observer patterns.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gui/controller/DashboardController.hpp>
#include <gui/ipc/IEngineProxy.hpp>
#include <gui/ipc/IFeedProxy.hpp>
#include <gui/model/DashboardModel.hpp>
#include <gui/model/IModelObserver.hpp>
#include <gui/view/IRendererBridge.hpp>
#include <gui/view/render/headless/HeadlessRenderer.hpp>
#include <gui/view/render/tui/TuiRenderer.hpp>
#include <proto/Commands.hpp>
#include <proto/Events.hpp>
#include <proto/Types.hpp>

namespace pulse::gui::test {

namespace {

using ::testing::_;
using ::testing::AtLeast;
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

class MockRendererBridge : public IRendererBridge {
public:
    MOCK_METHOD(bool, shouldClose, (), (const, noexcept, override));
    MOCK_METHOD(void, beginFrame, (), (override));
    MOCK_METHOD(void, endFrame, (), (override));
    MOCK_METHOD(bool, beginTab, (std::string_view title), (override));
    MOCK_METHOD(void, endTab, (), (override));
    MOCK_METHOD(void, drawText, (std::string_view text), (override));
    MOCK_METHOD(void, drawMetric, (std::string_view label, std::string_view value), (override));
    MOCK_METHOD(void, drawTableRow, (std::span<const std::string_view> columns), (override));
};

class MockModelObserver : public IModelObserver {
public:
    MOCK_METHOD(void, onModelUpdated, (const DashboardModel& model), (override));
};

} // namespace

TEST(DashboardControllerTest, RejectsNullDependencies) {
    auto validEngine = [] { return std::make_unique<NiceMock<MockEngineProxy>>(); };
    auto validFeed = [] { return std::make_unique<NiceMock<MockFeedProxy>>(); };
    auto validRenderer = [] { return std::make_unique<HeadlessRenderer>(); };

    EXPECT_THROW((DashboardController{nullptr, validFeed(), validRenderer()}),
                 std::invalid_argument);
    EXPECT_THROW((DashboardController{validEngine(), nullptr, validRenderer()}),
                 std::invalid_argument);
    EXPECT_THROW((DashboardController{validEngine(), validFeed(), nullptr}), std::invalid_argument);
}

TEST(MvcBridgeTest, StepFrameDrainsEventsNotifiesObserversAndRendersAllTabs) {
    auto mockEngine = std::make_unique<NiceMock<MockEngineProxy>>();
    auto* enginePtr = mockEngine.get();
    auto mockRenderer = std::make_unique<StrictMock<MockRendererBridge>>();
    auto* rendererPtr = mockRenderer.get();

    EXPECT_CALL(*enginePtr, drainEvents(_)).WillOnce([](std::vector<proto::EngineEvent>& out) {
        out.push_back(proto::BookDepthEvent{
            .timestamp = 100,
            .price = 10'000,
            .totalQty = 40,
            .side = proto::Side::Buy,
            .levelIdx = 0,
        });
        out.push_back(proto::EngineStatusEvent{
            .timestamp = 100,
            .sequenceNumber = 5,
            .ringOccupancy = 1,
            .engineState = proto::EngineState::Running,
        });
    });

    EXPECT_CALL(*rendererPtr, beginFrame()).Times(1);
    EXPECT_CALL(*rendererPtr, beginTab("LOB Depth")).WillOnce(Return(true));
    EXPECT_CALL(*rendererPtr, beginTab("Telemetry")).WillOnce(Return(true));
    EXPECT_CALL(*rendererPtr, beginTab("Feed Control")).WillOnce(Return(true));
    EXPECT_CALL(*rendererPtr, beginTab("Config & Operator")).WillOnce(Return(true));
    EXPECT_CALL(*rendererPtr, endTab()).Times(4);
    EXPECT_CALL(*rendererPtr, drawTableRow(_)).Times(AtLeast(1));
    EXPECT_CALL(*rendererPtr, drawMetric(_, _)).Times(AtLeast(1));
    EXPECT_CALL(*rendererPtr, drawText(_)).Times(AtLeast(1));
    EXPECT_CALL(*rendererPtr, endFrame()).Times(1);

    DashboardController controller{std::move(mockEngine),
                                   std::make_unique<NiceMock<MockFeedProxy>>(),
                                   std::move(mockRenderer)};

    StrictMock<MockModelObserver> observer;
    controller.model().addObserver(&observer);
    EXPECT_CALL(observer, onModelUpdated(_)).Times(1);

    controller.stepFrame();
    controller.model().removeObserver(&observer);
}

TEST(MvcBridgeTest, HeadlessRendererRecordsRenderedTabsAndRunStopsOnRequest) {
    auto headless = std::make_unique<HeadlessRenderer>();
    auto* headlessPtr = headless.get();

    DashboardController controller{std::make_unique<NiceMock<MockEngineProxy>>(),
                                   std::make_unique<NiceMock<MockFeedProxy>>(),
                                   std::move(headless)};
    controller.stepFrame();

    EXPECT_EQ(headlessPtr->frameCount(), 1U);
    ASSERT_EQ(headlessPtr->renderedTabs().size(), 4U);
    EXPECT_EQ(headlessPtr->renderedTabs()[0], "LOB Depth");
    EXPECT_EQ(headlessPtr->renderedTabs()[1], "Telemetry");
    EXPECT_EQ(headlessPtr->renderedTabs()[2], "Feed Control");
    EXPECT_EQ(headlessPtr->renderedTabs()[3], "Config & Operator");

    headlessPtr->requestClose();
    controller.run();
    EXPECT_EQ(headlessPtr->frameCount(), 1U);
}

TEST(MvcBridgeTest, TuiRendererFormatsAllPanelsAndOrderBookTable) {
    std::ostringstream out;
    auto mockEngine = std::make_unique<NiceMock<MockEngineProxy>>();
    auto* enginePtr = mockEngine.get();
    auto tui = std::make_unique<TuiRenderer>(out);
    auto* tuiPtr = tui.get();

    EXPECT_CALL(*enginePtr, drainEvents(_)).WillOnce([](std::vector<proto::EngineEvent>& events) {
        events.push_back(proto::BookDepthEvent{
            .timestamp = 100,
            .price = 10'050,
            .totalQty = 25,
            .side = proto::Side::Buy,
            .levelIdx = 0,
        });
        events.push_back(proto::EngineStatusEvent{
            .timestamp = 100,
            .sequenceNumber = 7,
            .ringOccupancy = 2,
            .engineState = proto::EngineState::Running,
        });
    });

    DashboardController controller{std::move(mockEngine),
                                   std::make_unique<NiceMock<MockFeedProxy>>(), std::move(tui)};
    controller.stepFrame();

    const std::string rendered = out.str();
    EXPECT_NE(rendered.find("=== PulseOME Live TUI ==="), std::string::npos);
    EXPECT_NE(rendered.find("--- LOB Depth ---"), std::string::npos);
    EXPECT_NE(rendered.find("--- Telemetry ---"), std::string::npos);
    EXPECT_NE(rendered.find("--- Feed Control ---"), std::string::npos);
    EXPECT_NE(rendered.find("--- Config & Operator ---"), std::string::npos);
    EXPECT_NE(rendered.find("Bid Qty"), std::string::npos);
    EXPECT_NE(rendered.find("10050"), std::string::npos);
    EXPECT_NE(rendered.find("Running"), std::string::npos);
    EXPECT_NE(rendered.find("Controls:"), std::string::npos);

    EXPECT_FALSE(tuiPtr->shouldClose());
    tuiPtr->requestClose();
    EXPECT_TRUE(tuiPtr->shouldClose());
}

} // namespace pulse::gui::test
