/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ISourceConfigLoader.hpp
 * @brief Definition of abstract source-specific configuration loader interface.
 */

#pragma once

#include <memory>
#include <string_view>

#include <nlohmann/json.hpp>

#include <feed/ISourceConfig.hpp>

namespace pulse::feed {

class ISourceConfigLoader {
public:
    virtual ~ISourceConfigLoader() = default;

    ISourceConfigLoader(const ISourceConfigLoader&) = delete;
    ISourceConfigLoader& operator=(const ISourceConfigLoader&) = delete;
    ISourceConfigLoader(ISourceConfigLoader&&) = delete;
    ISourceConfigLoader& operator=(ISourceConfigLoader&&) = delete;

    virtual std::string_view sourceName() const noexcept = 0;
    [[nodiscard]] virtual UPtrSourceConfig load(const nlohmann::json& json) const = 0;

protected:
    ISourceConfigLoader() = default;
};

using UPtrSourceConfigLoader = std::unique_ptr<ISourceConfigLoader>;

} // namespace pulse::feed
