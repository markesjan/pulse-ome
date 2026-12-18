/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  HeadlessRenderer.hpp
 * @brief Headless IRendererBridge implementation for automated CI testing.
 */

#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gui/view/IRendererBridge.hpp>

namespace pulse::gui {

class HeadlessRenderer final : public IRendererBridge {
public:
    void requestClose() noexcept;

    bool shouldClose() const noexcept override;
    void beginFrame() override;
    void endFrame() override;
    bool beginTab(std::string_view title) override;
    void endTab() override;
    void drawText(std::string_view text) override;
    void drawMetric(std::string_view label, std::string_view value) override;
    void drawTableRow(std::span<const std::string_view> columns) override;

    std::size_t frameCount() const noexcept;
    const std::vector<std::string>& renderedTabs() const noexcept;
    const std::vector<std::string>& texts() const noexcept;
    const std::vector<std::pair<std::string, std::string>>& metrics() const noexcept;
    const std::vector<std::vector<std::string>>& tableRows() const noexcept;

private:
    bool closeRequested{false};
    std::size_t frames{0};
    std::vector<std::string> tabs;
    std::vector<std::string> drawnTexts;
    std::vector<std::pair<std::string, std::string>> drawnMetrics;
    std::vector<std::vector<std::string>> drawnRows;
};

} // namespace pulse::gui
