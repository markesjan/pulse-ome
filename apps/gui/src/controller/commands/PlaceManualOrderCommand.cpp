/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PlaceManualOrderCommand.cpp
 * @brief Implementation of PlaceManualOrderCommand.
 */

#include <gui/controller/commands/PlaceManualOrderCommand.hpp>

namespace pulse::gui {

PlaceManualOrderCommand::PlaceManualOrderCommand(IEngineService& engineService,
                                                 proto::OrderMessage order) noexcept
    : service{engineService}, orderMsg{order} {}

bool PlaceManualOrderCommand::execute() {
    return service.sendManualOrder(orderMsg);
}

bool PlaceManualOrderCommand::undo() {
    return false;
}

bool PlaceManualOrderCommand::canUndo() const noexcept {
    return false;
}

std::string_view PlaceManualOrderCommand::name() const noexcept {
    return "PlaceManualOrder";
}

} // namespace pulse::gui
