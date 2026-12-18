/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedControlView.cpp
 * @brief Implementation of FeedControlView.
 */

#include <gui/view/panels/FeedControlView.hpp>

#include <format>

namespace pulse::gui {

std::string_view FeedControlView::title() const noexcept {
    return "Feed Control";
}

void FeedControlView::onModelUpdated(const DashboardModel& model) {
    speed = model.config().speedMultiplier;
}

void FeedControlView::render(IRendererBridge& renderer) const {
    if (!renderer.beginTab(title()))
        return;

    renderer.drawMetric("Speed Multiplier", std::format("{:.2f}", speed));
    renderer.drawText("Controls: Play / Pause / Step / Stop");

    renderer.endTab();
}

} // namespace pulse::gui
