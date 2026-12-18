/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  RemoteProxyTest.cpp
 * @brief Unit tests for RemoteEngineProxy and RemoteFeedProxy.
 */

#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include <bus/ChannelCapacities.hpp>
#include <bus/inproc/InProcessChannelFactory.hpp>
#include <gui/ipc/RemoteEngineProxy.hpp>
#include <gui/ipc/RemoteFeedProxy.hpp>
#include <proto/Commands.hpp>
#include <proto/Events.hpp>
#include <proto/Types.hpp>

namespace pulse::gui::test {

TEST(RemoteEngineProxyTest, DrainsBatchedEventsInBackgroundAndRejectsNullChannel) {
    EXPECT_THROW((RemoteEngineProxy{nullptr}), std::invalid_argument);

    const bus::InProcessChannelFactory<bus::DEFAULT_CHANNEL_CAPACITIES> factory;
    auto eventCh = factory.createEventChannel();
    auto* rawEventCh = eventCh.get();

    RemoteEngineProxy proxy{std::move(eventCh)};
    EXPECT_TRUE(proxy.isConnected());

    ASSERT_TRUE(rawEventCh->tryPush(proto::EngineEvent{proto::EngineStatusEvent{
        .timestamp = 500,
        .sequenceNumber = 12,
        .ringOccupancy = 0,
        .engineState = proto::EngineState::Running,
    }}));
    ASSERT_TRUE(rawEventCh->tryPush(proto::EngineEvent{proto::LatencyTelemetryEvent{
        .timestamp = 501,
        .orderId = 7,
        .engineCycles = 95,
    }}));

    std::vector<proto::EngineEvent> drained;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (drained.size() < 2U && std::chrono::steady_clock::now() < deadline) {
        std::vector<proto::EngineEvent> chunk;
        proxy.drainEvents(chunk);
        drained.insert(drained.end(), chunk.begin(), chunk.end());
        if (drained.size() < 2U)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    ASSERT_EQ(drained.size(), 2U);
    ASSERT_TRUE(std::holds_alternative<proto::EngineStatusEvent>(drained[0]));
    EXPECT_EQ(std::get<proto::EngineStatusEvent>(drained[0]).sequenceNumber, 12ULL);
    ASSERT_TRUE(std::holds_alternative<proto::LatencyTelemetryEvent>(drained[1]));
    EXPECT_EQ(std::get<proto::LatencyTelemetryEvent>(drained[1]).engineCycles, 95ULL);
}

TEST(RemoteFeedProxyTest, ValidatesAndDispatchesCommandsAndRejectsNullChannel) {
    EXPECT_THROW((RemoteFeedProxy{nullptr}), std::invalid_argument);

    const bus::InProcessChannelFactory<bus::DEFAULT_CHANNEL_CAPACITIES> factory;
    auto cmdCh = factory.createCommandChannel();
    auto* rawCmdCh = cmdCh.get();

    RemoteFeedProxy proxy{std::move(cmdCh)};
    EXPECT_TRUE(proxy.isConnected());

    EXPECT_FALSE(proxy.sendCommand(proto::FeedCommand{.action = proto::FeedAction::Invalid}));
    EXPECT_FALSE(proxy.sendCommand(
        proto::FeedCommand{.action = proto::FeedAction::SetSpeed, .speedMultiplier = -1.0}));
    EXPECT_TRUE(proxy.sendCommand(proto::FeedCommand{.action = proto::FeedAction::Play}));

    proto::FeedCommand receivedCmd{};
    ASSERT_TRUE(rawCmdCh->tryPop(receivedCmd));
    EXPECT_EQ(receivedCmd.action, proto::FeedAction::Play);
}

} // namespace pulse::gui::test
