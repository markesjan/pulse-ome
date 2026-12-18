/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IRendererBridge.hpp
 * @brief Definition of the Bridge interface decoupling GUI views from rendering backends.
 */

#pragma once

#include <memory>
#include <span>
#include <string_view>

namespace pulse::gui {

class IRendererBridge {
public:
    virtual ~IRendererBridge() = default;

    IRendererBridge(const IRendererBridge&) = delete;
    IRendererBridge& operator=(const IRendererBridge&) = delete;
    IRendererBridge(IRendererBridge&&) = delete;
    IRendererBridge& operator=(IRendererBridge&&) = delete;

    virtual bool shouldClose() const noexcept = 0;
    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;
    virtual bool beginTab(std::string_view title) = 0;
    virtual void endTab() = 0;
    virtual void drawText(std::string_view text) = 0;
    virtual void drawMetric(std::string_view label, std::string_view value) = 0;
    virtual void drawTableRow(std::span<const std::string_view> columns) = 0;

protected:
    IRendererBridge() = default;
};

using UPtrRendererBridge = std::unique_ptr<IRendererBridge>;

} // namespace pulse::gui
