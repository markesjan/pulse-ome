/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IFeedProxy.hpp
 * @brief Definition of abstract proxy interface for controlling the ingest feed.
 */

#pragma once

#include <memory>

#include <proto/Commands.hpp>

namespace pulse::gui {

class IFeedProxy {
public:
    virtual ~IFeedProxy() = default;

    IFeedProxy(const IFeedProxy&) = delete;
    IFeedProxy& operator=(const IFeedProxy&) = delete;
    IFeedProxy(IFeedProxy&&) = delete;
    IFeedProxy& operator=(IFeedProxy&&) = delete;

    [[nodiscard]] virtual bool sendCommand(const proto::FeedCommand& command) = 0;
    virtual bool isConnected() const noexcept = 0;

protected:
    IFeedProxy() = default;
};

using UPtrFeedProxy = std::unique_ptr<IFeedProxy>;

} // namespace pulse::gui
