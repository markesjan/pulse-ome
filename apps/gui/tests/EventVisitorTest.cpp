/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EventVisitorTest.cpp
 * @brief Unit tests for EventVisitor dispatch over heterogeneous EngineEvent streams.
 */

#include <gtest/gtest.h>

#include <vector>

#include <gui/model/DashboardModel.hpp>
#include <gui/model/IEventVisitor.hpp>
#include <gui/model/events/MetricsAggregatorVisitor.hpp>
#include <gui/model/events/OrderBookUpdateVisitor.hpp>
#include <proto/Events.hpp>
#include <proto/Types.hpp>

namespace pulse::gui::test {

TEST(EventVisitorTest, DispatchesHeterogeneousEventsToVisitors) {
    DashboardModel model;
    OrderBookUpdateVisitor bookVisitor{model};
    MetricsAggregatorVisitor metricsVisitor{model};

    const std::vector<proto::EngineEvent> events{
        proto::BookDepthEvent{
            .timestamp = 1'000,
            .price = 10'000,
            .totalQty = 50,
            .side = proto::Side::Buy,
            .levelIdx = 0,
        },
        proto::BookDepthEvent{
            .timestamp = 1'100,
            .price = 10'200,
            .totalQty = 25,
            .side = proto::Side::Sell,
            .levelIdx = 0,
        },
        proto::TradeEvent{
            .timestamp = 1'200,
            .tradeId = 1,
            .makerOrderId = 10,
            .takerOrderId = 20,
            .price = 10'200,
            .quantity = 15,
            .takerSide = proto::Side::Buy,
        },
        proto::LatencyTelemetryEvent{
            .timestamp = 1'200,
            .orderId = 20,
            .engineCycles = 120,
        },
        proto::EngineStatusEvent{
            .timestamp = 1'300,
            .sequenceNumber = 42,
            .ringOccupancy = 3,
            .engineState = proto::EngineState::Running,
        },
    };

    for (const proto::EngineEvent& ev : events) {
        dispatchEvent(ev, bookVisitor);
        dispatchEvent(ev, metricsVisitor);
    }

    ASSERT_EQ(model.bids().size(), 1U);
    EXPECT_EQ(model.bids().at(10'000), 50U);
    ASSERT_EQ(model.asks().size(), 1U);
    EXPECT_EQ(model.asks().at(10'200), 25U);

    ASSERT_EQ(model.recentTrades().size(), 1U);
    EXPECT_EQ(model.recentTrades().front().tradeId, 1ULL);
    EXPECT_EQ(model.telemetry().totalTrades, 1ULL);

    EXPECT_EQ(model.telemetry().totalOrders, 42ULL);
    EXPECT_EQ(model.telemetry().inboundRingOccupancy, 3U);
    EXPECT_EQ(model.telemetry().engineState, proto::EngineState::Running);
    EXPECT_EQ(model.latencyPercentiles().p50, 120ULL);
}

TEST(EventVisitorTest, BookDepthZeroQuantityRemovesLevelAndComputesLatencyPercentiles) {
    DashboardModel model;
    OrderBookUpdateVisitor bookVisitor{model};
    MetricsAggregatorVisitor metricsVisitor{model};

    dispatchEvent(proto::EngineEvent{proto::BookDepthEvent{
                      .timestamp = 100,
                      .price = 5'000,
                      .totalQty = 10,
                      .side = proto::Side::Buy,
                      .levelIdx = 0,
                  }},
                  bookVisitor);
    ASSERT_EQ(model.bids().size(), 1U);

    dispatchEvent(proto::EngineEvent{proto::BookDepthEvent{
                      .timestamp = 200,
                      .price = 5'000,
                      .totalQty = 0,
                      .side = proto::Side::Buy,
                      .levelIdx = 0,
                  }},
                  bookVisitor);
    EXPECT_TRUE(model.bids().empty());

    for (proto::CpuCycles c = 1; c <= 1'000; ++c) {
        dispatchEvent(proto::EngineEvent{proto::LatencyTelemetryEvent{
                          .timestamp = c,
                          .orderId = c,
                          .engineCycles = c * 10,
                      }},
                      metricsVisitor);
    }

    const LatencyPercentiles pct = model.latencyPercentiles();
    EXPECT_EQ(pct.p50, 5'000ULL);
    EXPECT_EQ(pct.p90, 9'000ULL);
    EXPECT_EQ(pct.p99, 9'900ULL);
    EXPECT_EQ(pct.p999, 9'990ULL);
}

} // namespace pulse::gui::test
