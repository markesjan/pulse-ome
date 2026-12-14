/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ShmConfig.hpp
 * @brief Definition of POSIX shared memory transport configuration.
 */

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace pulse::bus {

inline constexpr std::string_view DEFAULT_INBOUND_SHM_NAME = "/pulse_inbound";
inline constexpr std::string_view DEFAULT_OUTBOUND_SHM_NAME = "/pulse_outbound";
inline constexpr std::string_view DEFAULT_FEED_CTRL_SHM_NAME = "/pulse_feed_ctrl";

enum class ShmOpenMode : std::uint8_t {
    Create = 0,
    Attach = 1,
};

struct ShmChannelConfig {
    std::string name{};
    ShmOpenMode mode{ShmOpenMode::Create};
    bool lockMemory{false};
};

} // namespace pulse::bus
