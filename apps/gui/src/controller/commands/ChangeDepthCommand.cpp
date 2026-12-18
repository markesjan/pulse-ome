/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ChangeDepthCommand.cpp
 * @brief Implementation of ChangeDepthCommand.
 */

#include <gui/controller/commands/ChangeDepthCommand.hpp>

#include <stdexcept>

namespace pulse::gui {

ChangeDepthCommand::ChangeDepthCommand(DashboardModel& targetModel, std::size_t depth)
    : model{targetModel}, newDepth{depth} {
    if (newDepth == 0)
        throw std::invalid_argument("Depth levels must be greater than 0");
}

bool ChangeDepthCommand::execute() {
    prevMemento = model.createMemento();
    DashboardConfig updated = model.config();
    updated.depthLevels = newDepth;
    model.setConfig(updated);
    model.notifyObservers();
    return true;
}

bool ChangeDepthCommand::undo() {
    if (!prevMemento.has_value())
        return false;

    model.restoreMemento(*prevMemento);
    model.notifyObservers();
    return true;
}

bool ChangeDepthCommand::canUndo() const noexcept {
    return true;
}

std::string_view ChangeDepthCommand::name() const noexcept {
    return "ChangeDepth";
}

} // namespace pulse::gui
