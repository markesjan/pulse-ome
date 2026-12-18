/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  TelemetryView.hpp
 * @brief Observer view rendering engine telemetry and latency percentiles.
 */

#pragma once

#include <string_view>

#include <gui/model/DashboardModel.hpp>
#include <gui/view/IView.hpp>

namespace pulse::gui {

class TelemetryView final : public IView {
public:
    std::string_view title() const noexcept override;
    void onModelUpdated(const DashboardModel& model) override;
    void render(IRendererBridge& renderer) const override;

private:
    LatencyPercentiles percentiles{};
    EngineTelemetry telemetry{};
};

} // namespace pulse::gui
