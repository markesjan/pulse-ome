/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IView.hpp
 * @brief Definition of the View interface combining Observer and Bridge rendering.
 */

#pragma once

#include <memory>
#include <string_view>

#include <gui/model/IModelObserver.hpp>
#include <gui/view/IRendererBridge.hpp>

namespace pulse::gui {

class IView : public IModelObserver {
public:
    ~IView() override = default;

    virtual std::string_view title() const noexcept = 0;
    virtual void render(IRendererBridge& renderer) const = 0;

protected:
    IView() = default;
};

using UPtrView = std::unique_ptr<IView>;

} // namespace pulse::gui
