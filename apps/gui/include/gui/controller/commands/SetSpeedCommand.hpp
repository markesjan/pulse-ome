/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SetSpeedCommand.hpp
 * @brief Undoable Command updating playback speed multiplier via Memento and IFeedProxy.
 */

#pragma once

#include <optional>
#include <string_view>

#include <gui/controller/ICommand.hpp>
#include <gui/ipc/IFeedProxy.hpp>
#include <gui/model/ConfigMemento.hpp>
#include <gui/model/DashboardModel.hpp>

namespace pulse::gui {

class SetSpeedCommand final : public ICommand {
public:
    SetSpeedCommand(DashboardModel& targetModel, IFeedProxy& feedProxy, double speed);

    bool execute() override;
    bool undo() override;
    bool canUndo() const noexcept override;
    std::string_view name() const noexcept override;

private:
    DashboardModel& model;
    IFeedProxy& feed;
    double newSpeed;
    std::optional<ConfigMemento> prevMemento;
};

} // namespace pulse::gui
