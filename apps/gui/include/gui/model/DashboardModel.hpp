/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardModel.hpp
 * @brief Definition of DashboardModel (MVC Model, Observer Subject, Memento Originator).
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <vector>

#include <gui/model/ConfigMemento.hpp>
#include <gui/model/DashboardConfig.hpp>
#include <gui/model/IModelObserver.hpp>
#include <proto/Events.hpp>
#include <proto/Types.hpp>

namespace pulse::gui {

struct LatencyPercentiles {
    proto::CpuCycles p50{0};
    proto::CpuCycles p90{0};
    proto::CpuCycles p99{0};
    proto::CpuCycles p999{0};
};

struct EngineTelemetry {
    std::uint64_t totalTrades{0};
    std::uint64_t totalOrders{0};
    std::uint32_t inboundRingOccupancy{0};
    proto::EngineState engineState{proto::EngineState::Offline};
};

class DashboardModel {
public:
    static constexpr std::size_t MAX_RECENT_TRADES = 100;
    static constexpr std::size_t MAX_LATENCY_SAMPLES = 10'000;

    using BidMap = std::map<proto::Price, proto::Quantity, std::greater<>>;
    using AskMap = std::map<proto::Price, proto::Quantity>;

    void addObserver(IModelObserver* observer);
    void removeObserver(IModelObserver* observer);
    void notifyObservers() const;

    void updateBookLevel(const proto::BookDepthEvent& event);
    void recordTrade(const proto::TradeEvent& event);
    void recordLatency(const proto::LatencyTelemetryEvent& event);
    void updateStatus(const proto::EngineStatusEvent& event);
    void setConfig(const DashboardConfig& newConfig);

    [[nodiscard]] ConfigMemento createMemento() const noexcept;
    void restoreMemento(const ConfigMemento& memento);

    const DashboardConfig& config() const noexcept;
    const BidMap& bids() const noexcept;
    const AskMap& asks() const noexcept;
    const std::deque<proto::TradeEvent>& recentTrades() const noexcept;
    const EngineTelemetry& telemetry() const noexcept;
    LatencyPercentiles latencyPercentiles() const;

private:
    DashboardConfig cfg{};
    BidMap bidLevels;
    AskMap askLevels;
    std::deque<proto::TradeEvent> trades;
    std::deque<proto::CpuCycles> latencySamples;
    EngineTelemetry metrics{};
    std::vector<IModelObserver*> observers;
};

} // namespace pulse::gui
