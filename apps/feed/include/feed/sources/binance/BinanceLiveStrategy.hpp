/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceLiveStrategy.hpp
 * @brief Definition of live Binance WebSocket market data ingestion strategy.
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>

#include <bus/SpscRingBuffer.hpp>
#include <feed/IIngestionStrategy.hpp>
#include <feed/IWebSocketClient.hpp>
#include <feed/sources/binance/BinanceConfig.hpp>
#include <feed/sources/binance/BinanceWsAdapter.hpp>
#include <proto/Messages.hpp>

namespace pulse::feed {

class BinanceLiveStrategy final : public IIngestionStrategy {
public:
    static constexpr std::size_t RING_CAPACITY = 65'536;

    explicit BinanceLiveStrategy(UPtrWebSocketClient wsClient);
    BinanceLiveStrategy(UPtrWebSocketClient wsClient, BinanceConfig adapterConfig);
    ~BinanceLiveStrategy() override;

    [[nodiscard]] std::optional<proto::OrderMessage> next() override;
    void reset() override;
    bool isExhausted() const noexcept override;

private:
    using RingBufferType = bus::SpscRingBuffer<proto::OrderMessage, RING_CAPACITY>;

    UPtrWebSocketClient client;
    BinanceWsAdapter adapter;
    std::unique_ptr<RingBufferType> ring;
    std::atomic<bool> resetRequested{false};
    std::atomic<bool> closed{false};
};

} // namespace pulse::feed
