/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceWsAdapter.cpp
 * @brief Implementation of the BinanceWsAdapter class.
 */

#include <feed/sources/binance/BinanceWsAdapter.hpp>

#include <nlohmann/json.hpp>

#include <charconv>
#include <cmath>
#include <limits>
#include <optional>
#include <stdexcept>
#include <system_error>

namespace pulse::feed {

namespace {

std::optional<std::uint64_t> parseScaledDecimal(std::string_view text,
                                                std::uint64_t scale) noexcept {
    if (text.empty())
        return std::nullopt;

    double val = 0.0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, val);
    if (ec != std::errc{} || ptr != end || !std::isfinite(val) || val < 0.0)
        return std::nullopt;

    const double scaled = val * static_cast<double>(scale);
    if (!std::isfinite(scaled) ||
        scaled > static_cast<double>(std::numeric_limits<long long>::max()))
        return std::nullopt;

    const long long rounded = std::llround(scaled);
    if (rounded < 0)
        return std::nullopt;

    return static_cast<std::uint64_t>(rounded);
}

} // namespace

std::size_t BinanceWsAdapter::LevelKeyHash::operator()(const LevelKey& key) const noexcept {
    const std::size_t h1 = std::hash<proto::Price>{}(key.price);
    const std::size_t h2 = std::hash<std::int8_t>{}(static_cast<std::int8_t>(key.side));
    return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6U) + (h1 >> 2U));
}

BinanceWsAdapter::BinanceWsAdapter() : BinanceWsAdapter{BinanceConfig{}} {}

BinanceWsAdapter::BinanceWsAdapter(BinanceConfig config) : cfg{std::move(config)} {
    if (cfg.priceScale == 0 || cfg.qtyScale == 0)
        throw std::invalid_argument("BinanceConfig scales must be greater than 0");
}

std::vector<proto::OrderMessage> BinanceWsAdapter::adapt(std::string_view rawJson) {
    std::vector<proto::OrderMessage> messages;

    const auto doc = nlohmann::json::parse(rawJson, nullptr, false);
    if (doc.is_discarded() || !doc.is_object())
        return messages;

    const auto eventIt = doc.find("e");
    if (eventIt == doc.end() || !eventIt->is_string() ||
        eventIt->get_ref<const std::string&>() != "depthUpdate")
        return messages;

    const auto timeIt = doc.find("E");
    if (timeIt == doc.end() || !timeIt->is_number_integer())
        return messages;

    const auto eventTimeMs = timeIt->get<std::int64_t>();
    if (eventTimeMs < 0)
        return messages;

    const proto::Timestamp timestamp = static_cast<proto::Timestamp>(eventTimeMs) * 1'000'000ULL;

    const auto processSide = [&](const char* fieldName, proto::Side side) {
        const auto levelsIt = doc.find(fieldName);
        if (levelsIt == doc.end() || !levelsIt->is_array())
            return;

        for (const auto& level : *levelsIt) {
            if (!level.is_array() || level.size() < 2)
                continue;
            if (!level[0].is_string() || !level[1].is_string())
                continue;

            const auto priceOpt =
                parseScaledDecimal(level[0].get_ref<const std::string&>(), cfg.priceScale);
            const auto qtyOpt =
                parseScaledDecimal(level[1].get_ref<const std::string&>(), cfg.qtyScale);
            if (!priceOpt.has_value() || !qtyOpt.has_value())
                continue;

            if (*priceOpt == 0 || *qtyOpt > std::numeric_limits<proto::Quantity>::max())
                continue;

            const proto::Price price = *priceOpt;
            const auto quantity = static_cast<proto::Quantity>(*qtyOpt);
            const LevelKey key{side, price};

            if (quantity == 0) {
                const auto existingIt = activeOrders.find(key);
                if (existingIt != activeOrders.end()) {
                    messages.push_back(proto::OrderMessage{
                        .timestamp = timestamp,
                        .orderId = existingIt->second,
                        .price = price,
                        .quantity = 0,
                        .action = proto::OrderAction::FullCancel,
                        .side = side,
                    });
                    activeOrders.erase(existingIt);
                }
                continue;
            }

            const proto::OrderId newId = nextOrderId++;
            const auto [existingIt, inserted] = activeOrders.try_emplace(key, newId);
            if (!inserted) {
                messages.push_back(proto::OrderMessage{
                    .timestamp = timestamp,
                    .orderId = existingIt->second,
                    .price = price,
                    .quantity = 0,
                    .action = proto::OrderAction::FullCancel,
                    .side = side,
                });
                existingIt->second = newId;
            }

            messages.push_back(proto::OrderMessage{
                .timestamp = timestamp,
                .orderId = newId,
                .price = price,
                .quantity = quantity,
                .action = proto::OrderAction::New,
                .side = side,
            });
        }
    };

    processSide("b", proto::Side::Buy);
    processSide("a", proto::Side::Sell);
    return messages;
}

void BinanceWsAdapter::reset() noexcept {
    activeOrders.clear();
    nextOrderId = 0;
}

} // namespace pulse::feed
