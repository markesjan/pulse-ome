/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ShmChannelFactory.hpp
 * @brief Definition of POSIX shared memory transport channel factory.
 */

#pragma once

#include <memory>
#include <string>

#include <bus/ChannelCapacities.hpp>
#include <bus/IChannelFactory.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <bus/shm/ShmTransportChannel.hpp>

namespace pulse::bus {

template <ChannelCapacities Caps>
    requires(Caps.isValid())
class ShmChannelFactory final : public IChannelFactory {
public:
    explicit ShmChannelFactory(ShmOpenMode openMode) noexcept
        : ShmChannelFactory{openMode, false} {}

    ShmChannelFactory(ShmOpenMode openMode, bool lock) noexcept
        : mode{openMode}, lockMemory{lock} {}

    UPtrOrderChannel createOrderChannel() const override {
        return std::make_unique<ShmTransportChannel<proto::OrderMessage, Caps.order>>(
            ShmChannelConfig{
                .name = std::string{DEFAULT_INBOUND_SHM_NAME},
                .mode = mode,
                .lockMemory = lockMemory,
            });
    }

    UPtrEventChannel createEventChannel() const override {
        return std::make_unique<ShmTransportChannel<proto::EngineEvent, Caps.event>>(
            ShmChannelConfig{
                .name = std::string{DEFAULT_OUTBOUND_SHM_NAME},
                .mode = mode,
                .lockMemory = lockMemory,
            });
    }

    UPtrCommandChannel createCommandChannel() const override {
        return std::make_unique<ShmTransportChannel<proto::FeedCommand, Caps.command>>(
            ShmChannelConfig{
                .name = std::string{DEFAULT_FEED_CTRL_SHM_NAME},
                .mode = mode,
                .lockMemory = lockMemory,
            });
    }

private:
    ShmOpenMode mode;
    bool lockMemory;
};

} // namespace pulse::bus
