/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceConfig.cpp
 * @brief Implementation of BinanceConfig::createStrategy().
 */

#include <feed/sources/binance/BinanceConfig.hpp>

#include <memory>
#include <utility>

#include <feed/IxWebSocketClient.hpp>
#include <feed/sources/binance/BinanceLiveStrategy.hpp>

namespace pulse::feed {

UPtrIngestStrategy BinanceConfig::createStrategy() const {
    auto wsClient = std::make_unique<IxWebSocketClient>(url);
    return std::make_unique<BinanceLiveStrategy>(std::move(wsClient), *this);
}

} // namespace pulse::feed
