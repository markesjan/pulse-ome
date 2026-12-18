/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderBookUpdateVisitor.hpp
 * @brief Concrete Visitor updating DashboardModel order book and trades.
 */

#pragma once

#include <gui/model/events/EventVisitorBase.hpp>

namespace pulse::gui {

class OrderBookUpdateVisitor final : public EventVisitorBase {
public:
    explicit OrderBookUpdateVisitor(DashboardModel& targetModel) noexcept;

    using EventVisitorBase::visit;
    void visit(const proto::TradeEvent& event) override;
    void visit(const proto::BookDepthEvent& event) override;
};

} // namespace pulse::gui
