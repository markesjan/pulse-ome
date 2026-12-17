/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IxWebSocketClient.hpp
 * @brief Definition of IXWebSocket-backed WebSocket client.
 */

#pragma once

#include <memory>
#include <string>

#include <feed/IWebSocketClient.hpp>

namespace ix {
class WebSocket;
}

namespace pulse::feed {

class IxWebSocketClient final : public IWebSocketClient {
public:
    explicit IxWebSocketClient(std::string endpointUrl);
    ~IxWebSocketClient() override;

    void start(MessageCallback onMessage, CloseCallback onClose) override;
    void stop() override;

private:
    std::unique_ptr<ix::WebSocket> ws;
};

} // namespace pulse::feed
