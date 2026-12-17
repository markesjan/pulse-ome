/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticConfigLoader.hpp
 * @brief Definition of JSON configuration loader for SyntheticGeneratorStrategy.
 */

#pragma once

#include <feed/ISourceConfigLoader.hpp>

namespace pulse::feed {

class SyntheticConfigLoader final : public ISourceConfigLoader {
public:
    std::string_view sourceName() const noexcept override;
    [[nodiscard]] UPtrSourceConfig load(const nlohmann::json& json) const override;
};

} // namespace pulse::feed
