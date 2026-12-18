/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  CommandHistory.hpp
 * @brief Definition of CommandHistory managing Undo/Redo stacks for operator commands.
 */

#pragma once

#include <cstddef>
#include <vector>

#include <gui/controller/ICommand.hpp>

namespace pulse::gui {

class CommandHistory {
public:
    bool execute(UPtrCommand command);
    bool undo();
    bool redo();

    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    std::size_t undoCount() const noexcept;
    std::size_t redoCount() const noexcept;

private:
    std::vector<UPtrCommand> undoStack;
    std::vector<UPtrCommand> redoStack;
};

} // namespace pulse::gui
