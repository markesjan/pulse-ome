/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardConfig.hpp
 * @brief Definition of operator-configurable dashboard parameters.
 */

#pragma once

#include <cstddef>

namespace pulse::gui {

struct DashboardConfig {
    double speedMultiplier{0.0};
    std::size_t depthLevels{10};
};

} // namespace pulse::gui
