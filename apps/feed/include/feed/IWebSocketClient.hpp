/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IWebSocketClient.hpp
 * @brief Definition of abstract WebSocket client interface for live market feeds.
 */

#pragma once

#include <functional>
#include <memory>
#include <string_view>

namespace pulse::feed {

class IWebSocketClient {
public:
    using MessageCallback = std::function<void(std::string_view)>;
    using CloseCallback = std::function<void()>;

    virtual ~IWebSocketClient() = default;

    IWebSocketClient(const IWebSocketClient&) = delete;
    IWebSocketClient& operator=(const IWebSocketClient&) = delete;
    IWebSocketClient(IWebSocketClient&&) = delete;
    IWebSocketClient& operator=(IWebSocketClient&&) = delete;

    virtual void start(MessageCallback onMessage, CloseCallback onClose) = 0;
    virtual void stop() = 0;

protected:
    IWebSocketClient() = default;
};

using UPtrWebSocketClient = std::unique_ptr<IWebSocketClient>;

} // namespace pulse::feed
