/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardModel.cpp
 * @brief Implementation of the DashboardModel class.
 */

#include <gui/model/DashboardModel.hpp>

#include <algorithm>
#include <stdexcept>

namespace pulse::gui {

void DashboardModel::addObserver(IModelObserver* observer) {
    if (!observer)
        return;

    if (std::ranges::find(observers, observer) == observers.end())
        observers.push_back(observer);
}

void DashboardModel::removeObserver(IModelObserver* observer) {
    std::erase(observers, observer);
}

void DashboardModel::notifyObservers() const {
    for (IModelObserver* observer : observers)
        observer->onModelUpdated(*this);
}

void DashboardModel::updateBookLevel(const proto::BookDepthEvent& event) {
    if (event.side == proto::Side::Buy) {
        if (event.totalQty == 0)
            bidLevels.erase(event.price);
        else
            bidLevels[event.price] = event.totalQty;
    } else {
        if (event.totalQty == 0)
            askLevels.erase(event.price);
        else
            askLevels[event.price] = event.totalQty;
    }
}

void DashboardModel::recordTrade(const proto::TradeEvent& event) {
    if (trades.size() == MAX_RECENT_TRADES)
        trades.pop_front();
    trades.push_back(event);
    ++metrics.totalTrades;
}

void DashboardModel::recordLatency(const proto::LatencyTelemetryEvent& event) {
    if (latencySamples.size() == MAX_LATENCY_SAMPLES)
        latencySamples.pop_front();
    latencySamples.push_back(event.engineCycles);
}

void DashboardModel::updateStatus(const proto::EngineStatusEvent& event) {
    metrics.totalOrders = event.sequenceNumber;
    metrics.inboundRingOccupancy = event.ringOccupancy;
    metrics.engineState = event.engineState;
}

void DashboardModel::setConfig(const DashboardConfig& newConfig) {
    if (newConfig.speedMultiplier < 0.0)
        throw std::invalid_argument("speedMultiplier must be >= 0");
    if (newConfig.depthLevels == 0)
        throw std::invalid_argument("depthLevels must be > 0");

    cfg = newConfig;
}

ConfigMemento DashboardModel::createMemento() const noexcept {
    return ConfigMemento{cfg};
}

void DashboardModel::restoreMemento(const ConfigMemento& memento) {
    cfg = memento.state;
}

const DashboardConfig& DashboardModel::config() const noexcept {
    return cfg;
}

const DashboardModel::BidMap& DashboardModel::bids() const noexcept {
    return bidLevels;
}

const DashboardModel::AskMap& DashboardModel::asks() const noexcept {
    return askLevels;
}

const std::deque<proto::TradeEvent>& DashboardModel::recentTrades() const noexcept {
    return trades;
}

const EngineTelemetry& DashboardModel::telemetry() const noexcept {
    return metrics;
}

LatencyPercentiles DashboardModel::latencyPercentiles() const {
    if (latencySamples.empty())
        return LatencyPercentiles{};

    std::vector<proto::CpuCycles> sorted{latencySamples.begin(), latencySamples.end()};
    std::ranges::sort(sorted);

    const auto atPerMille = [&sorted](std::size_t perMille) noexcept -> proto::CpuCycles {
        const std::size_t idx = (sorted.size() - 1) * perMille / 1'000U;
        return sorted[idx];
    };

    return LatencyPercentiles{
        .p50 = atPerMille(500),
        .p90 = atPerMille(900),
        .p99 = atPerMille(990),
        .p999 = atPerMille(999),
    };
}

} // namespace pulse::gui
