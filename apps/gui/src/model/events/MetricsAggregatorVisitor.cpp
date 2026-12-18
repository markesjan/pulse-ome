/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  MetricsAggregatorVisitor.cpp
 * @brief Implementation of MetricsAggregatorVisitor.
 */

#include <gui/model/events/MetricsAggregatorVisitor.hpp>

namespace pulse::gui {

MetricsAggregatorVisitor::MetricsAggregatorVisitor(DashboardModel& targetModel) noexcept
    : EventVisitorBase{targetModel} {}

void MetricsAggregatorVisitor::visit(const proto::LatencyTelemetryEvent& event) {
    model.recordLatency(event);
}

void MetricsAggregatorVisitor::visit(const proto::EngineStatusEvent& event) {
    model.updateStatus(event);
}

} // namespace pulse::gui
