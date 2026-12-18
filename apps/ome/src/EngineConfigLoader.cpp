/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineConfigLoader.cpp
 * @brief Implementation of the EngineConfigLoader class.
 */

#include <ome/EngineConfigLoader.hpp>

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace pulse::ome {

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

bool readBool(const nlohmann::json& json, const char* key) {
    const auto& field = json.at(key);
    if (!field.is_boolean())
        throw std::invalid_argument(std::string{"Invalid boolean for "} + key);

    return field.get<bool>();
}

} // namespace

EngineConfig EngineConfigLoader::loadFromFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Failed to open engine config file: " + path.string());

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return parse(buffer.str());
}

EngineConfig EngineConfigLoader::parse(std::string_view jsonText) {
    const auto doc = nlohmann::json::parse(jsonText, nullptr, false);
    if (doc.is_discarded() || !doc.is_object())
        throw std::invalid_argument("Engine config must be a valid JSON object");

    EngineConfig cfg;

    if (doc.contains("maxOrders")) {
        cfg.maxOrders = readUnsigned<std::size_t>(doc, "maxOrders");
        if (cfg.maxOrders == 0)
            throw std::invalid_argument("maxOrders must be greater than 0");
    }

    if (doc.contains("maxPrice")) {
        cfg.maxPrice = readUnsigned<Price>(doc, "maxPrice");
        if (cfg.maxPrice == 0)
            throw std::invalid_argument("maxPrice must be greater than 0");
    }

    if (doc.contains("bookDepth"))
        cfg.bookDepth = readUnsigned<std::size_t>(doc, "bookDepth");

    if (doc.contains("statusIntervalMs")) {
        const auto ms = readUnsigned<std::int64_t>(doc, "statusIntervalMs");
        cfg.statusInterval = std::chrono::milliseconds{ms};
    }

    if (doc.contains("cpuCore")) {
        const auto& field = doc.at("cpuCore");
        if (!field.is_number_integer())
            throw std::invalid_argument("Invalid integer for cpuCore");

        const auto raw = field.get<std::int64_t>();
        if (raw < -1 || raw > std::numeric_limits<int>::max())
            throw std::invalid_argument("cpuCore must be >= -1");

        cfg.cpuCore = static_cast<int>(raw);
    }

    if (doc.contains("lockMemory"))
        cfg.lockMemory = readBool(doc, "lockMemory");

    if (doc.contains("publishLatency"))
        cfg.publishLatency = readBool(doc, "publishLatency");

    return cfg;
}

} // namespace pulse::ome
