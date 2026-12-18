/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  RemoteEngineProxy.cpp
 * @brief Implementation of the RemoteEngineProxy class.
 */

#include <gui/ipc/RemoteEngineProxy.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>

#include <bus/Backoff.hpp>

namespace pulse::gui {

RemoteEngineProxy::RemoteEngineProxy(bus::UPtrEventChannel eventCh)
    : eventChannel{std::move(eventCh)} {
    if (!eventChannel)
        throw std::invalid_argument("Outbound event channel must not be null");

    workerThread = std::jthread{[this](std::stop_token token) { drainLoop(token); }};
}

RemoteEngineProxy::~RemoteEngineProxy() {
    workerThread.request_stop();
    if (workerThread.joinable())
        workerThread.join();
}

void RemoteEngineProxy::drainEvents(std::vector<proto::EngineEvent>& outEvents) {
    outEvents.clear();
    const std::scoped_lock lock{eventsMutex};
    outEvents.swap(pendingEvents);
}

bool RemoteEngineProxy::isConnected() const noexcept {
    return !eventChannel->isClosed();
}

void RemoteEngineProxy::drainLoop(std::stop_token stopToken) {
    constexpr std::size_t MAX_BATCH = 256;
    std::size_t spinCount = 0;
    proto::EngineEvent ev{};
    std::vector<proto::EngineEvent> localBatch;
    localBatch.reserve(MAX_BATCH);

    while (!stopToken.stop_requested() && !eventChannel->isClosed()) {
        while (localBatch.size() < MAX_BATCH && eventChannel->tryPop(ev))
            localBatch.push_back(ev);

        if (!localBatch.empty()) {
            spinCount = 0;
            const std::scoped_lock lock{eventsMutex};
            pendingEvents.insert(pendingEvents.end(), localBatch.begin(), localBatch.end());
            localBatch.clear();
        } else {
            bus::backoff(spinCount);
        }
    }
}

} // namespace pulse::gui
