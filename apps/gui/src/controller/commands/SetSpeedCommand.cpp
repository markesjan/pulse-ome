/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SetSpeedCommand.cpp
 * @brief Implementation of SetSpeedCommand.
 */

#include <gui/controller/commands/SetSpeedCommand.hpp>

#include <cmath>
#include <stdexcept>

#include <proto/Commands.hpp>

namespace pulse::gui {

SetSpeedCommand::SetSpeedCommand(DashboardModel& targetModel,
                                 IEngineService& engineService,
                                 double speed)
    : model{targetModel}, service{engineService}, newSpeed{speed} {
    if (!std::isfinite(newSpeed) || newSpeed < 0.0)
        throw std::invalid_argument("Speed multiplier must be finite and >= 0");
}

bool SetSpeedCommand::execute() {
    prevMemento = model.createMemento();
    DashboardConfig updated = model.config();
    updated.speedMultiplier = newSpeed;

    const proto::FeedCommand cmd{
        .action = proto::FeedAction::SetSpeed,
        .speedMultiplier = newSpeed,
    };
    if (!service.sendFeedCommand(cmd))
        return false;

    model.setConfig(updated);
    model.notifyObservers();
    return true;
}

bool SetSpeedCommand::undo() {
    if (!prevMemento.has_value())
        return false;

    const ConfigMemento currentMemento = model.createMemento();
    model.restoreMemento(*prevMemento);
    const proto::FeedCommand cmd{
        .action = proto::FeedAction::SetSpeed,
        .speedMultiplier = model.config().speedMultiplier,
    };
    if (!service.sendFeedCommand(cmd)) {
        model.restoreMemento(currentMemento);
        return false;
    }

    model.notifyObservers();
    return true;
}

bool SetSpeedCommand::canUndo() const noexcept {
    return true;
}

std::string_view SetSpeedCommand::name() const noexcept {
    return "SetSpeed";
}

} // namespace pulse::gui
