/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PlaceManualOrderCommand.hpp
 * @brief Non-undoable Command submitting a manual order via IEngineService.
 */

#pragma once

#include <string_view>

#include <gui/IEngineService.hpp>
#include <gui/controller/ICommand.hpp>
#include <proto/Messages.hpp>

namespace pulse::gui {

class PlaceManualOrderCommand final : public ICommand {
public:
    PlaceManualOrderCommand(IEngineService& engineService, proto::OrderMessage order) noexcept;

    bool execute() override;
    bool undo() override;
    bool canUndo() const noexcept override;
    std::string_view name() const noexcept override;

private:
    IEngineService& service;
    proto::OrderMessage orderMsg;
};

} // namespace pulse::gui
