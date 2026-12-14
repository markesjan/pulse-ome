/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  Backoff.hpp
 * @brief Definition of two-stage spin-then-yield backoff utility.
 */

#pragma once

#include <emmintrin.h>

#include <cstddef>
#include <thread>

namespace pulse::bus {

inline constexpr std::size_t SPIN_LIMIT = 64;

inline void backoff(std::size_t& spinCount) noexcept {
    if (spinCount < SPIN_LIMIT) {
        _mm_pause();
        ++spinCount;
    } else {
        std::this_thread::yield();
    }
}

} // namespace pulse::bus
