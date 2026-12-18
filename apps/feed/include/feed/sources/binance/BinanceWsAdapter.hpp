/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceWsAdapter.hpp
 * @brief Definition of adapter translating Binance depthUpdate JSON payloads into OrderMessages.
 */

#pragma once

#include <string_view>
#include <unordered_map>
#include <vector>

#include <feed/sources/binance/BinanceConfig.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed {

class BinanceWsAdapter {
public:
    BinanceWsAdapter();
    explicit BinanceWsAdapter(BinanceConfig config);

    [[nodiscard]] std::vector<proto::OrderMessage> adapt(std::string_view rawJson);
    void reset() noexcept;

private:
    BinanceConfig cfg;
    std::unordered_map<proto::Price, proto::OrderId> activeBids;
    std::unordered_map<proto::Price, proto::OrderId> activeAsks;
    proto::OrderId nextOrderId{0};
};

} // namespace pulse::feed
