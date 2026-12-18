/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderBookView.cpp
 * @brief Implementation of OrderBookView.
 */

#include <gui/view/panels/OrderBookView.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace pulse::gui {

std::string_view OrderBookView::title() const noexcept {
    return "LOB Depth";
}

void OrderBookView::onModelUpdated(const DashboardModel& model) {
    const std::size_t depth = model.config().depthLevels;

    topBids.clear();
    for (const auto& [price, qty] : model.bids()) {
        if (topBids.size() >= depth)
            break;
        topBids.push_back(DepthLine{price, qty});
    }

    topAsks.clear();
    for (const auto& [price, qty] : model.asks()) {
        if (topAsks.size() >= depth)
            break;
        topAsks.push_back(DepthLine{price, qty});
    }
}

void OrderBookView::render(IRendererBridge& renderer) const {
    if (!renderer.beginTab(title()))
        return;

    const std::size_t rows = std::max(topBids.size(), topAsks.size());
    if (rows == 0) {
        renderer.drawText("Order book is empty");
    } else {
        constexpr std::array<std::string_view, 4> header{"Bid Qty", "Bid Px", "Ask Px", "Ask Qty"};
        renderer.drawTableRow(header);
    }

    for (std::size_t i = 0; i < rows; ++i) {
        const std::string bidPx = i < topBids.size() ? std::to_string(topBids[i].price) : "-";
        const std::string bidQty = i < topBids.size() ? std::to_string(topBids[i].qty) : "-";
        const std::string askPx = i < topAsks.size() ? std::to_string(topAsks[i].price) : "-";
        const std::string askQty = i < topAsks.size() ? std::to_string(topAsks[i].qty) : "-";
        const std::array<std::string_view, 4> cols{bidQty, bidPx, askPx, askQty};
        renderer.drawTableRow(cols);
    }

    renderer.endTab();
}

} // namespace pulse::gui
