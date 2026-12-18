/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedControlView.hpp
 * @brief Observer view rendering feed playback state and speed multiplier.
 */

#pragma once

#include <string_view>

#include <gui/model/DashboardModel.hpp>
#include <gui/view/IView.hpp>

namespace pulse::gui {

class FeedControlView final : public IView {
public:
    std::string_view title() const noexcept override;
    void onModelUpdated(const DashboardModel& model) override;
    void render(IRendererBridge& renderer) const override;

private:
    double speed{0.0};
};

} // namespace pulse::gui
