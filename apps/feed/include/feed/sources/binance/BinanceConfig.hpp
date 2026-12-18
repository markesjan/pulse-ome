/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceConfig.hpp
 * @brief Definition of BinanceConfig for live Binance WebSocket ingestion.
 */

#pragma once

#include <cstdint>
#include <string>

#include <feed/ISourceConfig.hpp>

namespace pulse::feed {

class BinanceConfig final : public ISourceConfig {
public:
    std::string url{"wss://stream.binance.com:9443/ws/btcusdt@depth@100ms"};
    std::uint64_t priceScale{100};
    std::uint64_t qtyScale{1'000};

    [[nodiscard]] UPtrIngestStrategy createStrategy() const override;
};

} // namespace pulse::feed
