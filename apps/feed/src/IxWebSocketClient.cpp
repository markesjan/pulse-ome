/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IxWebSocketClient.cpp
 * @brief Implementation of the IxWebSocketClient class.
 */

#include <feed/IxWebSocketClient.hpp>

#include <ixwebsocket/IXWebSocket.h>

#include <atomic>
#include <memory>
#include <stdexcept>
#include <utility>

namespace pulse::feed {

IxWebSocketClient::IxWebSocketClient(std::string endpointUrl)
    : ws{std::make_unique<ix::WebSocket>()} {
    if (endpointUrl.empty())
        throw std::invalid_argument("WebSocket endpoint URL must not be empty");

    ws->setUrl(endpointUrl);
    ws->disableAutomaticReconnection();
}

IxWebSocketClient::~IxWebSocketClient() {
    stop();
}

void IxWebSocketClient::start(MessageCallback onMessage, CloseCallback onClose) {
    auto closedOnce = std::make_shared<std::atomic<bool>>(false);

    ws->setOnMessageCallback(
        [msgCb = std::move(onMessage), closeCb = std::move(onClose),
         closedOnce = std::move(closedOnce)](const ix::WebSocketMessagePtr& msg) {
            switch (msg->type) {
                case ix::WebSocketMessageType::Message:
                    if (msgCb)
                        msgCb(msg->str);
                    break;
                case ix::WebSocketMessageType::Close:
                case ix::WebSocketMessageType::Error:
                    if (!closedOnce->exchange(true, std::memory_order::acq_rel) && closeCb)
                        closeCb();
                    break;
                default:
                    break;
            }
        });

    ws->start();
}

void IxWebSocketClient::stop() {
    ws->stop();
}

} // namespace pulse::feed
