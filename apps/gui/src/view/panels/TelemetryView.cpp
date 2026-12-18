/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  TelemetryView.cpp
 * @brief Implementation of TelemetryView.
 */

#include <gui/view/panels/TelemetryView.hpp>

#include <string>

#include <proto/Types.hpp>

namespace pulse::gui {

namespace {

std::string_view stateLabel(proto::EngineState state) noexcept {
    switch (state) {
        case proto::EngineState::Offline:
            return "Offline";
        case proto::EngineState::Starting:
            return "Starting";
        case proto::EngineState::Running:
            return "Running";
        case proto::EngineState::Stopping:
            return "Stopping";
    }
    return "Unknown";
}

} // namespace

std::string_view TelemetryView::title() const noexcept {
    return "Telemetry";
}

void TelemetryView::onModelUpdated(const DashboardModel& model) {
    percentiles = model.latencyPercentiles();
    telemetry = model.telemetry();
}

void TelemetryView::render(IRendererBridge& renderer) const {
    if (!renderer.beginTab(title()))
        return;

    renderer.drawMetric("Engine State", stateLabel(telemetry.engineState));
    renderer.drawMetric("Processed Orders", std::to_string(telemetry.totalOrders));
    renderer.drawMetric("Executed Trades", std::to_string(telemetry.totalTrades));
    renderer.drawMetric("Inbound Ring Occupancy", std::to_string(telemetry.inboundRingOccupancy));
    renderer.drawMetric("Latency p50 (cycles)", std::to_string(percentiles.p50));
    renderer.drawMetric("Latency p90 (cycles)", std::to_string(percentiles.p90));
    renderer.drawMetric("Latency p99 (cycles)", std::to_string(percentiles.p99));
    renderer.drawMetric("Latency p99.9 (cycles)", std::to_string(percentiles.p999));

    renderer.endTab();
}

} // namespace pulse::gui
