/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  RemoteFeedProxy.hpp
 * @brief Definition of RemoteFeedProxy validating and forwarding control commands to pulse_feed.
 */

#pragma once

#include <bus/IChannelFactory.hpp>
#include <gui/ipc/IFeedProxy.hpp>

namespace pulse::gui {

class RemoteFeedProxy final : public IFeedProxy {
public:
    explicit RemoteFeedProxy(bus::UPtrCommandChannel cmdCh);

    [[nodiscard]] bool sendCommand(const proto::FeedCommand& command) override;
    bool isConnected() const noexcept override;

private:
    bus::UPtrCommandChannel commandChannel;
};

} // namespace pulse::gui
