/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceConfigLoader.hpp
 * @brief Definition of JSON configuration loader for BinanceLiveStrategy.
 */

#pragma once

#include <feed/ISourceConfigLoader.hpp>

namespace pulse::feed {

class BinanceConfigLoader final : public ISourceConfigLoader {
public:
    std::string_view sourceName() const noexcept override;
    [[nodiscard]] UPtrSourceConfig load(const nlohmann::json& json) const override;
};

} // namespace pulse::feed
