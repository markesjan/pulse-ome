/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ConfigOperatorView.cpp
 * @brief Implementation of ConfigOperatorView.
 */

#include <gui/view/panels/ConfigOperatorView.hpp>

#include <format>
#include <string>

namespace pulse::gui {

std::string_view ConfigOperatorView::title() const noexcept {
    return "Config & Operator";
}

void ConfigOperatorView::onModelUpdated(const DashboardModel& model) {
    cfg = model.config();
}

void ConfigOperatorView::render(IRendererBridge& renderer) const {
    if (!renderer.beginTab(title()))
        return;

    renderer.drawMetric("Book Depth", std::to_string(cfg.depthLevels));
    renderer.drawMetric("Speed Multiplier", std::format("{:.2f}", cfg.speedMultiplier));
    renderer.drawText("Supports Undo/Redo via ConfigMemento");

    renderer.endTab();
}

} // namespace pulse::gui
