/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedControlCommand.cpp
 * @brief Implementation of FeedControlCommand.
 */

#include <gui/controller/commands/FeedControlCommand.hpp>

namespace pulse::gui {

FeedControlCommand::FeedControlCommand(IEngineService& engineService,
                                       proto::FeedAction action) noexcept
    : service{engineService}, feedAction{action} {}

bool FeedControlCommand::execute() {
    return service.sendFeedCommand(proto::FeedCommand{.action = feedAction});
}

bool FeedControlCommand::undo() {
    return false;
}

bool FeedControlCommand::canUndo() const noexcept {
    return false;
}

std::string_view FeedControlCommand::name() const noexcept {
    return "FeedControl";
}

} // namespace pulse::gui
