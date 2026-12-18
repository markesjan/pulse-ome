/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedControlCommand.hpp
 * @brief Non-undoable Command dispatching feed playback actions to IFeedProxy.
 */

#pragma once

#include <string_view>

#include <gui/controller/ICommand.hpp>
#include <gui/ipc/IFeedProxy.hpp>
#include <proto/Commands.hpp>

namespace pulse::gui {

class FeedControlCommand final : public ICommand {
public:
    FeedControlCommand(IFeedProxy& feedProxy, proto::FeedAction action) noexcept;

    bool execute() override;
    bool undo() override;
    bool canUndo() const noexcept override;
    std::string_view name() const noexcept override;

private:
    IFeedProxy& feed;
    proto::FeedAction feedAction;
};

} // namespace pulse::gui
