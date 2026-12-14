/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ChannelCapacities.hpp
 * @brief Definition of common transport bus capacity configuration.
 */

#pragma once

#include <bit>
#include <cstddef>

namespace pulse::bus {

struct ChannelCapacities {
    std::size_t order{0};
    std::size_t event{0};
    std::size_t command{0};

    constexpr bool isValid() const noexcept {
        return std::has_single_bit(order) && std::has_single_bit(event) &&
               std::has_single_bit(command);
    }
};

inline constexpr ChannelCapacities DEFAULT_CHANNEL_CAPACITIES{
    .order = 65'536,
    .event = 65'536,
    .command = 1'024,
};

static_assert(DEFAULT_CHANNEL_CAPACITIES.isValid());

} // namespace pulse::bus
