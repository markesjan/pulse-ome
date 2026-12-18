/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ICommand.hpp
 * @brief Definition of the Command interface for operator actions.
 */

#pragma once

#include <memory>
#include <string_view>

namespace pulse::gui {

class ICommand {
public:
    virtual ~ICommand() = default;

    ICommand(const ICommand&) = delete;
    ICommand& operator=(const ICommand&) = delete;
    ICommand(ICommand&&) = delete;
    ICommand& operator=(ICommand&&) = delete;

    virtual bool execute() = 0;
    virtual bool undo() = 0;
    virtual bool canUndo() const noexcept = 0;
    virtual std::string_view name() const noexcept = 0;

protected:
    ICommand() = default;
};

using UPtrCommand = std::unique_ptr<ICommand>;

} // namespace pulse::gui
