/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ConfigMemento.hpp
 * @brief Definition of ConfigMemento capturing DashboardConfig snapshots for Undo/Redo.
 */

#pragma once

#include <gui/model/DashboardConfig.hpp>

namespace pulse::gui {

class DashboardModel;

class ConfigMemento {
private:
    friend class DashboardModel;

    explicit ConfigMemento(const DashboardConfig& cfg) noexcept : state{cfg} {}

    DashboardConfig state;
};

} // namespace pulse::gui
