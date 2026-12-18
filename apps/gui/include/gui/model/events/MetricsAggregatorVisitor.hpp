/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  MetricsAggregatorVisitor.hpp
 * @brief Concrete Visitor updating DashboardModel latency and engine status metrics.
 */

#pragma once

#include <gui/model/events/EventVisitorBase.hpp>

namespace pulse::gui {

class MetricsAggregatorVisitor final : public EventVisitorBase {
public:
    explicit MetricsAggregatorVisitor(DashboardModel& targetModel) noexcept;

    using EventVisitorBase::visit;
    void visit(const proto::LatencyTelemetryEvent& event) override;
    void visit(const proto::EngineStatusEvent& event) override;
};

} // namespace pulse::gui
