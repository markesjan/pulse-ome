/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  TuiRenderer.cpp
 * @brief Implementation of the TuiRenderer class.
 */

#include <gui/view/render/tui/TuiRenderer.hpp>

#include <cstddef>
#include <format>
#include <iostream>
#include <iterator>
#include <print>

namespace pulse::gui {

TuiRenderer::TuiRenderer() : TuiRenderer{std::cout} {}

TuiRenderer::TuiRenderer(std::ostream& outStream) : out{outStream} {}

void TuiRenderer::requestClose() noexcept {
    closeRequested.store(true, std::memory_order_relaxed);
}

bool TuiRenderer::shouldClose() const noexcept {
    return closeRequested.load(std::memory_order_relaxed);
}

void TuiRenderer::beginFrame() {
    frameBuffer.clear();
    frameBuffer.append("\033[H\033[2J=== PulseOME Live TUI ===\n\n");
}

void TuiRenderer::endFrame() {
    frameBuffer.append(
        "Controls: [p] Play  [a] Pause  [s] Step  [x] Stop  [+/-] Speed  [[/]] Depth  [u] Undo  "
        "[r] Redo  [q] Quit\n");
    std::print(out, "{}", frameBuffer);
    out.flush();
}

bool TuiRenderer::beginTab(std::string_view title) {
    std::format_to(std::back_inserter(frameBuffer), "--- {} ---\n", title);
    return true;
}

void TuiRenderer::endTab() {
    frameBuffer.push_back('\n');
}

void TuiRenderer::drawText(std::string_view text) {
    std::format_to(std::back_inserter(frameBuffer), "  {}\n", text);
}

void TuiRenderer::drawMetric(std::string_view label, std::string_view value) {
    std::format_to(std::back_inserter(frameBuffer), "  {:<26} {}\n", label, value);
}

void TuiRenderer::drawTableRow(std::span<const std::string_view> columns) {
    frameBuffer.append("  ");
    for (std::size_t i = 0; i < columns.size(); ++i) {
        if (i > 0)
            frameBuffer.append(" | ");
        std::format_to(std::back_inserter(frameBuffer), "{:>10}", columns[i]);
    }
    frameBuffer.push_back('\n');
}

} // namespace pulse::gui
