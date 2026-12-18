/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceLiveStrategy.cpp
 * @brief Implementation of the BinanceLiveStrategy class.
 */

#include <feed/sources/binance/BinanceLiveStrategy.hpp>

#include <stdexcept>
#include <string_view>
#include <utility>

namespace pulse::feed {

BinanceLiveStrategy::BinanceLiveStrategy(UPtrWebSocketClient wsClient)
    : BinanceLiveStrategy{std::move(wsClient), BinanceConfig{}} {}

BinanceLiveStrategy::BinanceLiveStrategy(UPtrWebSocketClient wsClient, BinanceConfig adapterConfig)
    : client{std::move(wsClient)},
      adapter{std::move(adapterConfig)},
      ring{std::make_unique<RingBufferType>()} {
    if (!client)
        throw std::invalid_argument("WebSocket client must not be null");

    client->start(
        [this](std::string_view rawJson) {
            if (resetRequested.exchange(false, std::memory_order::acq_rel))
                adapter.reset();

            for (const proto::OrderMessage& msg : adapter.adapt(rawJson))
                (void)ring->tryPush(msg);
        },
        [this]() { closed.store(true, std::memory_order::release); });
}

BinanceLiveStrategy::~BinanceLiveStrategy() {
    if (client)
        client->stop();
}

std::optional<proto::OrderMessage> BinanceLiveStrategy::next() {
    proto::OrderMessage msg{};
    if (ring->tryPop(msg))
        return msg;
    return std::nullopt;
}

void BinanceLiveStrategy::reset() {
    resetRequested.store(true, std::memory_order::release);
    proto::OrderMessage discard{};
    while (ring->tryPop(discard)) {
    }
}

bool BinanceLiveStrategy::isExhausted() const noexcept {
    return closed.load(std::memory_order::acquire) && ring->empty();
}

} // namespace pulse::feed
