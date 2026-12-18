/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceConfigLoader.cpp
 * @brief Implementation of the BinanceConfigLoader class.
 */

#include <feed/sources/binance/BinanceConfigLoader.hpp>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>

#include <feed/sources/binance/BinanceConfig.hpp>

namespace pulse::feed {

namespace {

std::uint64_t readPositiveScale(const nlohmann::json& json, const char* key) {
    const auto& field = json.at(key);
    if (!field.is_number_unsigned())
        throw std::invalid_argument(std::string{"Invalid unsigned integer for "} + key);

    const auto val = field.get<std::uint64_t>();
    if (val == 0)
        throw std::invalid_argument(std::string{key} + " must be greater than 0");

    return val;
}

} // namespace

std::string_view BinanceConfigLoader::sourceName() const noexcept {
    return "binance";
}

UPtrSourceConfig BinanceConfigLoader::load(const nlohmann::json& json) const {
    if (!json.is_object())
        throw std::invalid_argument("binance config must be a JSON object");

    auto cfg = std::make_unique<BinanceConfig>();

    if (json.contains("url")) {
        const auto& urlField = json.at("url");
        if (!urlField.is_string() || urlField.get_ref<const std::string&>().empty())
            throw std::invalid_argument("binance url must be a non-empty string");
        cfg->url = urlField.get<std::string>();
    }

    if (json.contains("priceScale"))
        cfg->priceScale = readPositiveScale(json, "priceScale");

    if (json.contains("qtyScale"))
        cfg->qtyScale = readPositiveScale(json, "qtyScale");

    return cfg;
}

} // namespace pulse::feed
