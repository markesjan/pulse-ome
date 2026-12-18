/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderBookUpdateVisitor.cpp
 * @brief Implementation of OrderBookUpdateVisitor.
 */

#include <gui/model/events/OrderBookUpdateVisitor.hpp>

namespace pulse::gui {

OrderBookUpdateVisitor::OrderBookUpdateVisitor(DashboardModel& targetModel) noexcept
    : EventVisitorBase{targetModel} {}

void OrderBookUpdateVisitor::visit(const proto::TradeEvent& event) {
    model.recordTrade(event);
}

void OrderBookUpdateVisitor::visit(const proto::BookDepthEvent& event) {
    model.updateBookLevel(event);
}

} // namespace pulse::gui
