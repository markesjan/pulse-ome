/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineServiceTest.cpp
 * @brief Unit tests for EngineService event processing and channel orchestration.
 */

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include <bus/ChannelCapacities.hpp>
#include <bus/inproc/InProcessChannelFactory.hpp>
#include <bus/inproc/InProcessTransportChannel.hpp>
#include <ome/EngineConfig.hpp>
#include <ome/EngineService.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::ome {

namespace {

EngineConfig makeTestConfig() noexcept {
    EngineConfig cfg;
    cfg.maxOrders = 1'000;
    cfg.maxPrice = 50'000;
    cfg.bookDepth = 5;
    cfg.statusInterval = std::chrono::milliseconds{50};
    return cfg;
}

class EngineServiceTest : public testing::Test {
protected:
    bus::InProcessTransportChannel<proto::OrderMessage, 1'024>* rawInbound{nullptr};
    bus::InProcessTransportChannel<proto::EngineEvent, 1'024>* rawOutbound{nullptr};
    std::unique_ptr<EngineService> service;

    void SetUp() override {
        auto inCh = std::make_unique<bus::InProcessTransportChannel<proto::OrderMessage, 1'024>>();
        auto outCh = std::make_unique<bus::InProcessTransportChannel<proto::EngineEvent, 1'024>>();
        rawInbound = inCh.get();
        rawOutbound = outCh.get();
        service =
            std::make_unique<EngineService>(makeTestConfig(), std::move(inCh), std::move(outCh));
    }

    std::vector<proto::EngineEvent> drainOutbound() const {
        std::vector<proto::EngineEvent> events;
        proto::EngineEvent ev{};
        while (rawOutbound->tryPop(ev))
            events.push_back(ev);
        return events;
    }
};

} // namespace

TEST(EngineServiceConstructionTest, RejectsInvalidArguments) {
    auto validIn = [] {
        return std::make_unique<bus::InProcessTransportChannel<proto::OrderMessage, 64>>();
    };
    auto validOut = [] {
        return std::make_unique<bus::InProcessTransportChannel<proto::EngineEvent, 64>>();
    };

    EXPECT_THROW((EngineService{makeTestConfig(), nullptr, validOut()}), std::invalid_argument);
    EXPECT_THROW((EngineService{makeTestConfig(), validIn(), nullptr}), std::invalid_argument);

    auto badOrders = makeTestConfig();
    badOrders.maxOrders = 0;
    EXPECT_THROW((EngineService{badOrders, validIn(), validOut()}), std::invalid_argument);

    auto badPrice = makeTestConfig();
    badPrice.maxPrice = 0;
    EXPECT_THROW((EngineService{badPrice, validIn(), validOut()}), std::invalid_argument);
}

TEST_F(EngineServiceTest, MapsExternalIdsAndEmitsTradeAndLatencyEvents) {
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 1'000,
        .orderId = 900'001,
        .price = 10'000,
        .quantity = 50,
        .action = EventType::New,
        .side = Side::Sell,
    }));
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 2'000,
        .orderId = 900'002,
        .price = 10'000,
        .quantity = 30,
        .action = EventType::New,
        .side = Side::Buy,
    }));

    EXPECT_TRUE(service->pollOnce());
    EXPECT_TRUE(service->pollOnce());
    EXPECT_FALSE(service->pollOnce());
    EXPECT_EQ(service->processedCount(), 2ULL);
    EXPECT_EQ(service->tradeCount(), 1ULL);

    const auto events = drainOutbound();
    ASSERT_EQ(events.size(), 3U);

    ASSERT_TRUE(std::holds_alternative<proto::LatencyTelemetryEvent>(events[0]));
    EXPECT_EQ(std::get<proto::LatencyTelemetryEvent>(events[0]).orderId, 900'001ULL);

    ASSERT_TRUE(std::holds_alternative<proto::TradeEvent>(events[1]));
    const auto& trade = std::get<proto::TradeEvent>(events[1]);
    EXPECT_EQ(trade.makerOrderId, 900'001ULL);
    EXPECT_EQ(trade.takerOrderId, 900'002ULL);
    EXPECT_EQ(trade.takerSide, Side::Buy);
    EXPECT_EQ(trade.price, 10'000ULL);
    EXPECT_EQ(trade.quantity, 30U);

    ASSERT_TRUE(std::holds_alternative<proto::LatencyTelemetryEvent>(events[2]));
    EXPECT_EQ(std::get<proto::LatencyTelemetryEvent>(events[2]).orderId, 900'002ULL);
}

TEST_F(EngineServiceTest, UnknownCancelAndInvalidPriceDoNotCrash) {
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 1'000,
        .orderId = 123'456,
        .price = 0,
        .quantity = 10,
        .action = EventType::FullCancel,
        .side = Side::Buy,
    }));
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 2'000,
        .orderId = 123'457,
        .price = 100'000,
        .quantity = 10,
        .action = EventType::New,
        .side = Side::Buy,
    }));

    EXPECT_TRUE(service->pollOnce());
    EXPECT_TRUE(service->pollOnce());
    EXPECT_TRUE(drainOutbound().empty());
}

TEST_F(EngineServiceTest, PublishBookSnapshotAndStatusEmitExpectedEvents) {
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 1'000,
        .orderId = 10,
        .price = 10'000,
        .quantity = 40,
        .action = EventType::New,
        .side = Side::Buy,
    }));
    ASSERT_TRUE(rawInbound->tryPush(proto::OrderMessage{
        .timestamp = 2'000,
        .orderId = 20,
        .price = 10'200,
        .quantity = 25,
        .action = EventType::New,
        .side = Side::Sell,
    }));

    EXPECT_TRUE(service->pollOnce());
    EXPECT_TRUE(service->pollOnce());
    (void)drainOutbound();

    service->publishBookSnapshot(3'000);
    service->publishStatus(3'000, proto::EngineState::Running);

    const auto events = drainOutbound();
    ASSERT_EQ(events.size(), 3U);

    ASSERT_TRUE(std::holds_alternative<proto::BookDepthEvent>(events[0]));
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[0]).side, Side::Buy);
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[0]).price, 10'000ULL);
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[0]).totalQty, 40U);

    ASSERT_TRUE(std::holds_alternative<proto::BookDepthEvent>(events[1]));
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[1]).side, Side::Sell);
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[1]).price, 10'200ULL);
    EXPECT_EQ(std::get<proto::BookDepthEvent>(events[1]).totalQty, 25U);

    ASSERT_TRUE(std::holds_alternative<proto::EngineStatusEvent>(events[2]));
    EXPECT_EQ(std::get<proto::EngineStatusEvent>(events[2]).engineState,
              proto::EngineState::Running);
    EXPECT_EQ(std::get<proto::EngineStatusEvent>(events[2]).sequenceNumber, 2ULL);
}

TEST(EngineServiceRunTest, RunProcessesOrdersAndClosesOutboundOnStop) {
    const bus::InProcessChannelFactory<bus::DEFAULT_CHANNEL_CAPACITIES> factory;
    auto inCh = factory.createOrderChannel();
    auto outCh = factory.createEventChannel();
    auto* inPtr = inCh.get();
    auto* outPtr = outCh.get();

    EngineService service{makeTestConfig(), std::move(inCh), std::move(outCh)};

    ASSERT_TRUE(inPtr->tryPush(proto::OrderMessage{
        .timestamp = 1'000,
        .orderId = 1,
        .price = 10'000,
        .quantity = 15,
        .action = EventType::New,
        .side = Side::Buy,
    }));

    std::stop_source stopSrc;
    std::jthread worker{[&service, token = stopSrc.get_token()] { service.run(token); }};

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (service.processedCount() < 1ULL && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

    EXPECT_EQ(service.processedCount(), 1ULL);
    stopSrc.request_stop();
    worker.join();

    EXPECT_TRUE(outPtr->isClosed());
}

} // namespace pulse::ome
