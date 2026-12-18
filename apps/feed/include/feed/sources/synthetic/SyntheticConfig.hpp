/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticConfig.hpp
 * @brief Definition of SyntheticConfig for synthetic order generation.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include <feed/ISourceConfig.hpp>
#include <proto/Types.hpp>

namespace pulse::feed {

class SyntheticConfig final : public ISourceConfig {
public:
    std::uint32_t seed{42};
    std::optional<std::size_t> maxOrders{std::nullopt};
    std::uint8_t cancelPercent{10};
    proto::Price basePrice{10'000};
    double meanOffset{14.0};
    double stdDev{8.0};

    [[nodiscard]] UPtrIngestStrategy createStrategy() const override;
};

} // namespace pulse::feed
