/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticConfigLoader.cpp
 * @brief Implementation of the SyntheticConfigLoader class.
 */

#include <feed/sources/synthetic/SyntheticConfigLoader.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

#include <feed/sources/synthetic/SyntheticConfig.hpp>

namespace pulse::feed {

namespace {

template <typename T>
T readUnsigned(const nlohmann::json& json, const char* key) {
    const auto& field = json.at(key);
    if (!field.is_number_unsigned())
        throw std::invalid_argument(std::string{"Invalid unsigned integer for "} + key);

    const auto raw = field.get<std::uint64_t>();
    if (raw > std::numeric_limits<T>::max())
        throw std::invalid_argument(std::string{"Value out of range for "} + key);

    return static_cast<T>(raw);
}

double readFiniteDouble(const nlohmann::json& json, const char* key) {
    const auto& field = json.at(key);
    if (!field.is_number())
        throw std::invalid_argument(std::string{"Invalid number for "} + key);

    const double val = field.get<double>();
    if (!std::isfinite(val))
        throw std::invalid_argument(std::string{"Non-finite number for "} + key);

    return val;
}

} // namespace

std::string_view SyntheticConfigLoader::sourceName() const noexcept {
    return "synthetic";
}

UPtrSourceConfig SyntheticConfigLoader::load(const nlohmann::json& json) const {
    if (!json.is_object())
        throw std::invalid_argument("synthetic config must be a JSON object");

    auto cfg = std::make_unique<SyntheticConfig>();

    if (json.contains("seed"))
        cfg->seed = readUnsigned<std::uint32_t>(json, "seed");

    if (json.contains("maxOrders")) {
        if (json.at("maxOrders").is_null())
            cfg->maxOrders = std::nullopt;
        else
            cfg->maxOrders = readUnsigned<std::size_t>(json, "maxOrders");
    }

    if (json.contains("cancelPercent")) {
        cfg->cancelPercent = readUnsigned<std::uint8_t>(json, "cancelPercent");
        if (cfg->cancelPercent > 100)
            throw std::invalid_argument("cancelPercent must be in [0, 100]");
    }

    if (json.contains("basePrice")) {
        cfg->basePrice = readUnsigned<proto::Price>(json, "basePrice");
        if (cfg->basePrice == 0)
            throw std::invalid_argument("basePrice must be greater than 0");
    }

    if (json.contains("meanOffset"))
        cfg->meanOffset = readFiniteDouble(json, "meanOffset");

    if (json.contains("stdDev")) {
        cfg->stdDev = readFiniteDouble(json, "stdDev");
        if (cfg->stdDev <= 0.0)
            throw std::invalid_argument("stdDev must be greater than 0");
    }

    return cfg;
}

} // namespace pulse::feed
