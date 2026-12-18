/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderBookView.hpp
 * @brief Observer view rendering top bid/ask levels from DashboardModel.
 */

#pragma once

#include <string_view>
#include <vector>

#include <gui/model/DashboardModel.hpp>
#include <gui/view/IView.hpp>
#include <proto/Types.hpp>

namespace pulse::gui {

class OrderBookView final : public IView {
public:
    std::string_view title() const noexcept override;
    void onModelUpdated(const DashboardModel& model) override;
    void render(IRendererBridge& renderer) const override;

private:
    struct DepthLine {
        proto::Price price{0};
        proto::Quantity qty{0};
    };

    std::vector<DepthLine> topBids;
    std::vector<DepthLine> topAsks;
};

} // namespace pulse::gui
