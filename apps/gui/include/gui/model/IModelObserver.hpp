/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IModelObserver.hpp
 * @brief Definition of the Observer interface for dashboard views.
 */

#pragma once

namespace pulse::gui {

class DashboardModel;

class IModelObserver {
public:
    virtual ~IModelObserver() = default;

    IModelObserver(const IModelObserver&) = delete;
    IModelObserver& operator=(const IModelObserver&) = delete;
    IModelObserver(IModelObserver&&) = delete;
    IModelObserver& operator=(IModelObserver&&) = delete;

    virtual void onModelUpdated(const DashboardModel& model) = 0;

protected:
    IModelObserver() = default;
};

} // namespace pulse::gui
