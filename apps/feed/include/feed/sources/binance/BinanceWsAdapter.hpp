/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceWsAdapter.hpp
 * @brief Definition of adapter translating Binance depthUpdate JSON payloads into OrderMessages.
 */

#pragma once

#include <cstddef>
#include <cstdint>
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
    struct LevelKey {
        proto::Side side;
        proto::Price price;

        bool operator==(const LevelKey&) const = default;
    };

    struct LevelKeyHash {
        std::size_t operator()(const LevelKey& key) const noexcept;
    };

    BinanceConfig cfg;
    std::unordered_map<LevelKey, proto::OrderId, LevelKeyHash> activeOrders;
    proto::OrderId nextOrderId{0};
};

} // namespace pulse::feed
