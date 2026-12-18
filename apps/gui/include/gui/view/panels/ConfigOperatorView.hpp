/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ConfigOperatorView.hpp
 * @brief Observer view rendering operator configuration and Undo/Redo state.
 */

#pragma once

#include <string_view>

#include <gui/model/DashboardConfig.hpp>
#include <gui/model/DashboardModel.hpp>
#include <gui/view/IView.hpp>

namespace pulse::gui {

class ConfigOperatorView final : public IView {
public:
    std::string_view title() const noexcept override;
    void onModelUpdated(const DashboardModel& model) override;
    void render(IRendererBridge& renderer) const override;

private:
    DashboardConfig cfg{};
};

} // namespace pulse::gui
