/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  CommandHistory.cpp
 * @brief Implementation of the CommandHistory class.
 */

#include <gui/controller/CommandHistory.hpp>

#include <utility>

namespace pulse::gui {

bool CommandHistory::execute(UPtrCommand command) {
    if (!command || !command->execute())
        return false;

    if (command->canUndo()) {
        undoStack.push_back(std::move(command));
        redoStack.clear();
    }

    return true;
}

bool CommandHistory::undo() {
    if (undoStack.empty())
        return false;

    UPtrCommand cmd = std::move(undoStack.back());
    undoStack.pop_back();

    if (!cmd->undo()) {
        undoStack.push_back(std::move(cmd));
        return false;
    }

    redoStack.push_back(std::move(cmd));
    return true;
}

bool CommandHistory::redo() {
    if (redoStack.empty())
        return false;

    UPtrCommand cmd = std::move(redoStack.back());
    redoStack.pop_back();

    if (!cmd->execute()) {
        redoStack.push_back(std::move(cmd));
        return false;
    }

    undoStack.push_back(std::move(cmd));
    return true;
}

bool CommandHistory::canUndo() const noexcept {
    return !undoStack.empty();
}

bool CommandHistory::canRedo() const noexcept {
    return !redoStack.empty();
}

std::size_t CommandHistory::undoCount() const noexcept {
    return undoStack.size();
}

std::size_t CommandHistory::redoCount() const noexcept {
    return redoStack.size();
}

} // namespace pulse::gui
