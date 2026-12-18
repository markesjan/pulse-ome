/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineConfigLoader.hpp
 * @brief Definition of EngineConfigLoader for loading OME JSON configurations.
 */

#pragma once

#include <filesystem>
#include <string_view>

#include <ome/EngineConfig.hpp>

namespace pulse::ome {

class EngineConfigLoader {
public:
    [[nodiscard]] static EngineConfig loadFromFile(const std::filesystem::path& path);
    [[nodiscard]] static EngineConfig parse(std::string_view jsonText);
};

} // namespace pulse::ome
