/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  RemoteFeedProxy.cpp
 * @brief Implementation of the RemoteFeedProxy class.
 */

#include <gui/ipc/RemoteFeedProxy.hpp>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace pulse::gui {

RemoteFeedProxy::RemoteFeedProxy(bus::UPtrCommandChannel cmdCh) : commandChannel{std::move(cmdCh)} {
    if (!commandChannel)
        throw std::invalid_argument("Feed command channel must not be null");
}

bool RemoteFeedProxy::sendCommand(const proto::FeedCommand& command) {
    if (command.action == proto::FeedAction::Invalid)
        return false;

    if (command.action == proto::FeedAction::SetSpeed &&
        (!std::isfinite(command.speedMultiplier) || command.speedMultiplier < 0.0))
        return false;

    return commandChannel->tryPush(command);
}

bool RemoteFeedProxy::isConnected() const noexcept {
    return !commandChannel->isClosed();
}

} // namespace pulse::gui
