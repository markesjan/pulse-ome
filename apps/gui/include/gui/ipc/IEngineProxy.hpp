/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IEngineProxy.hpp
 * @brief Definition of abstract proxy interface for receiving events from OME.
 */

#pragma once

#include <memory>
#include <vector>

#include <proto/Events.hpp>

namespace pulse::gui {

class IEngineProxy {
public:
    virtual ~IEngineProxy() = default;

    IEngineProxy(const IEngineProxy&) = delete;
    IEngineProxy& operator=(const IEngineProxy&) = delete;
    IEngineProxy(IEngineProxy&&) = delete;
    IEngineProxy& operator=(IEngineProxy&&) = delete;

    virtual void drainEvents(std::vector<proto::EngineEvent>& outEvents) = 0;
    virtual bool isConnected() const noexcept = 0;

protected:
    IEngineProxy() = default;
};

using UPtrEngineProxy = std::unique_ptr<IEngineProxy>;

} // namespace pulse::gui
