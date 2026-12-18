/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterConfig.hpp
 * @brief Definition of LobsterConfig for LOBSTER CSV replay.
 */

#pragma once

#include <filesystem>
#include <utility>

#include <feed/ISourceConfig.hpp>

namespace pulse::feed {

class LobsterConfig final : public ISourceConfig {
public:
    std::filesystem::path inputFile{};

    LobsterConfig() = default;

    explicit LobsterConfig(std::filesystem::path path) : inputFile{std::move(path)} {}

    [[nodiscard]] UPtrIngestStrategy createStrategy() const override;
};

} // namespace pulse::feed
