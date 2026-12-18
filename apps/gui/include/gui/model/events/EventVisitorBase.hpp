/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EventVisitorBase.hpp
 * @brief Base Visitor adapter with empty default visit implementations.
 */

#pragma once

#include <gui/model/DashboardModel.hpp>
#include <gui/model/IEventVisitor.hpp>

namespace pulse::gui {

class EventVisitorBase : public IEventVisitor {
public:
    ~EventVisitorBase() override = default;

    void visit(const proto::TradeEvent&) override {}

    void visit(const proto::BookDepthEvent&) override {}

    void visit(const proto::LatencyTelemetryEvent&) override {}

    void visit(const proto::EngineStatusEvent&) override {}

protected:
    explicit EventVisitorBase(DashboardModel& targetModel) noexcept : model{targetModel} {}

    DashboardModel& model;
};

} // namespace pulse::gui
