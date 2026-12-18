/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedConfig.hpp
 * @brief Definition of the top-level FeedConfig structure.
 */

#pragma once

#include <feed/ISourceConfig.hpp>

namespace pulse::feed {

struct FeedConfig {
    bool autoPlay{false};
    double speed{0.0};
    bool lockMemory{false};
    UPtrSourceConfig source{};
};

} // namespace pulse::feed
