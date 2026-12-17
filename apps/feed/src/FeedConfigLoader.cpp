/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedConfigLoader.cpp
 * @brief Implementation of the FeedConfigLoader class.
 */

#include <feed/FeedConfigLoader.hpp>

#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

#include <feed/sources/binance/BinanceConfigLoader.hpp>
#include <feed/sources/lobster/LobsterConfigLoader.hpp>
#include <feed/sources/synthetic/SyntheticConfigLoader.hpp>

namespace pulse::feed {

FeedConfigLoader::FeedConfigLoader() {
    registerLoader(std::make_unique<SyntheticConfigLoader>());
    registerLoader(std::make_unique<LobsterConfigLoader>());
    registerLoader(std::make_unique<BinanceConfigLoader>());
}

void FeedConfigLoader::registerLoader(UPtrSourceConfigLoader loader) {
    if (!loader)
        throw std::invalid_argument("Source config loader must not be null");

    const std::string_view name = loader->sourceName();
    if (name.empty())
        throw std::invalid_argument("Source config loader name must not be empty");

    loaders.insert_or_assign(std::string{name}, std::move(loader));
}

FeedConfig FeedConfigLoader::loadFromFile(const std::filesystem::path& path) const {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Failed to open feed config file: " + path.string());

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return parse(buffer.str());
}

FeedConfig FeedConfigLoader::parse(std::string_view jsonText) const {
    const auto doc = nlohmann::json::parse(jsonText, nullptr, false);
    if (doc.is_discarded() || !doc.is_object())
        throw std::invalid_argument("Feed config must be a valid JSON object");

    FeedConfig cfg;

    if (doc.contains("autoPlay")) {
        if (!doc.at("autoPlay").is_boolean())
            throw std::invalid_argument("autoPlay must be a boolean");
        cfg.autoPlay = doc.at("autoPlay").get<bool>();
    }

    if (doc.contains("speed")) {
        const auto& speedField = doc.at("speed");
        if (!speedField.is_number())
            throw std::invalid_argument("speed must be a number");

        const double speed = speedField.get<double>();
        if (!std::isfinite(speed) || speed < 0.0)
            throw std::invalid_argument("speed must be a finite number >= 0");
        cfg.speed = speed;
    }

    if (doc.contains("lockMemory")) {
        if (!doc.at("lockMemory").is_boolean())
            throw std::invalid_argument("lockMemory must be a boolean");
        cfg.lockMemory = doc.at("lockMemory").get<bool>();
    }

    std::string sourceName = "synthetic";
    if (doc.contains("source")) {
        if (!doc.at("source").is_string())
            throw std::invalid_argument("source must be a string");
        sourceName = doc.at("source").get<std::string>();
    }

    const auto loaderIt = loaders.find(sourceName);
    if (loaderIt == loaders.end())
        throw std::invalid_argument("Unsupported feed source: " + sourceName);

    const auto subIt = doc.find(sourceName);
    if (subIt != doc.end())
        cfg.source = loaderIt->second->load(*subIt);
    else
        cfg.source = loaderIt->second->load(nlohmann::json::object());

    return cfg;
}

} // namespace pulse::feed
