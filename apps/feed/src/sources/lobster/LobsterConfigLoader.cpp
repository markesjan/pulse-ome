/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterConfigLoader.cpp
 * @brief Implementation of the LobsterConfigLoader class.
 */

#include <feed/sources/lobster/LobsterConfigLoader.hpp>

#include <memory>
#include <stdexcept>
#include <string>

#include <feed/sources/lobster/LobsterConfig.hpp>

namespace pulse::feed {

std::string_view LobsterConfigLoader::sourceName() const noexcept {
    return "lobster";
}

UPtrSourceConfig LobsterConfigLoader::load(const nlohmann::json& json) const {
    if (!json.is_object())
        throw std::invalid_argument("lobster config must be a JSON object");

    const auto it = json.find("inputFile");
    if (it == json.end() || !it->is_string() || it->get_ref<const std::string&>().empty())
        throw std::invalid_argument("lobster config requires a non-empty string inputFile");

    return std::make_unique<LobsterConfig>(it->get_ref<const std::string&>());
}

} // namespace pulse::feed
