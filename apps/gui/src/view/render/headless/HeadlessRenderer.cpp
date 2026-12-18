/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  HeadlessRenderer.cpp
 * @brief Implementation of the HeadlessRenderer class.
 */

#include <gui/view/render/headless/HeadlessRenderer.hpp>

namespace pulse::gui {

void HeadlessRenderer::requestClose() noexcept {
    closeRequested = true;
}

bool HeadlessRenderer::shouldClose() const noexcept {
    return closeRequested;
}

void HeadlessRenderer::beginFrame() {
    ++frames;
    tabs.clear();
    drawnTexts.clear();
    drawnMetrics.clear();
    drawnRows.clear();
}

void HeadlessRenderer::endFrame() {}

bool HeadlessRenderer::beginTab(std::string_view title) {
    tabs.emplace_back(title);
    return true;
}

void HeadlessRenderer::endTab() {}

void HeadlessRenderer::drawText(std::string_view text) {
    drawnTexts.emplace_back(text);
}

void HeadlessRenderer::drawMetric(std::string_view label, std::string_view value) {
    drawnMetrics.emplace_back(label, value);
}

void HeadlessRenderer::drawTableRow(std::span<const std::string_view> columns) {
    std::vector<std::string> row;
    row.reserve(columns.size());
    for (const std::string_view col : columns)
        row.emplace_back(col);
    drawnRows.push_back(std::move(row));
}

std::size_t HeadlessRenderer::frameCount() const noexcept {
    return frames;
}

const std::vector<std::string>& HeadlessRenderer::renderedTabs() const noexcept {
    return tabs;
}

const std::vector<std::string>& HeadlessRenderer::texts() const noexcept {
    return drawnTexts;
}

const std::vector<std::pair<std::string, std::string>>& HeadlessRenderer::metrics() const noexcept {
    return drawnMetrics;
}

const std::vector<std::vector<std::string>>& HeadlessRenderer::tableRows() const noexcept {
    return drawnRows;
}

} // namespace pulse::gui
