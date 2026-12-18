/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineConfig.hpp
 * @brief Definition of configuration parameters for the OME daemon service.
 */

#pragma once

#include <chrono>
#include <cstddef>

#include <ome/Types.hpp>

namespace pulse::ome {

struct EngineConfig {
    std::size_t maxOrders{10'000'000};
    Price maxPrice{100'000'000};
    std::size_t bookDepth{10};
    std::chrono::milliseconds statusInterval{100};
    int cpuCore{-1};
    bool lockMemory{false};
    bool publishLatency{true};
};

} // namespace pulse::ome
