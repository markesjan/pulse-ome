/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  RemoteEngineProxy.hpp
 * @brief Definition of RemoteEngineProxy draining outbound OME events on a worker thread.
 */

#pragma once

#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

#include <bus/IChannelFactory.hpp>
#include <gui/ipc/IEngineProxy.hpp>

namespace pulse::gui {

class RemoteEngineProxy final : public IEngineProxy {
public:
    explicit RemoteEngineProxy(bus::UPtrEventChannel eventCh);
    ~RemoteEngineProxy() override;

    void drainEvents(std::vector<proto::EngineEvent>& outEvents) override;
    bool isConnected() const noexcept override;

private:
    bus::UPtrEventChannel eventChannel;
    std::mutex eventsMutex;
    std::vector<proto::EngineEvent> pendingEvents;
    std::jthread workerThread;

    void drainLoop(std::stop_token stopToken);
};

} // namespace pulse::gui
