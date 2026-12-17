/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedConfigLoader.hpp
 * @brief Definition of FeedConfigLoader delegating source-specific parsing to registered loaders.
 */

#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

#include <feed/FeedConfig.hpp>
#include <feed/ISourceConfigLoader.hpp>

namespace pulse::feed {

class FeedConfigLoader {
public:
    FeedConfigLoader();

    void registerLoader(UPtrSourceConfigLoader loader);

    [[nodiscard]] FeedConfig loadFromFile(const std::filesystem::path& path) const;
    [[nodiscard]] FeedConfig parse(std::string_view jsonText) const;

private:
    std::unordered_map<std::string, UPtrSourceConfigLoader> loaders;
};

} // namespace pulse::feed
