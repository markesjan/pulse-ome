/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ChangeDepthCommand.hpp
 * @brief Undoable Command changing displayed order book depth levels via Memento.
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string_view>

#include <gui/controller/ICommand.hpp>
#include <gui/model/ConfigMemento.hpp>
#include <gui/model/DashboardModel.hpp>

namespace pulse::gui {

class ChangeDepthCommand final : public ICommand {
public:
    ChangeDepthCommand(DashboardModel& targetModel, std::size_t depth);

    bool execute() override;
    bool undo() override;
    bool canUndo() const noexcept override;
    std::string_view name() const noexcept override;

private:
    DashboardModel& model;
    std::size_t newDepth;
    std::optional<ConfigMemento> prevMemento;
};

} // namespace pulse::gui
