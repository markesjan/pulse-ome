/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  TuiRenderer.hpp
 * @brief Terminal ANSI IRendererBridge implementation for live console monitoring.
 */

#pragma once

#include <atomic>
#include <iosfwd>
#include <span>
#include <string>
#include <string_view>

#include <gui/view/IRendererBridge.hpp>

namespace pulse::gui {

class TuiRenderer final : public IRendererBridge {
public:
    TuiRenderer();
    explicit TuiRenderer(std::ostream& outStream);

    void requestClose() noexcept;

    bool shouldClose() const noexcept override;
    void beginFrame() override;
    void endFrame() override;
    bool beginTab(std::string_view title) override;
    void endTab() override;
    void drawText(std::string_view text) override;
    void drawMetric(std::string_view label, std::string_view value) override;
    void drawTableRow(std::span<const std::string_view> columns) override;

private:
    std::ostream& out;
    std::string frameBuffer;
    std::atomic<bool> closeRequested{false};
};

} // namespace pulse::gui
