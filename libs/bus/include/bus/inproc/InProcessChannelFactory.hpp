/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  InProcessChannelFactory.hpp
 * @brief Definition of in-process transport channel factory.
 */

#pragma once

#include <memory>

#include <bus/ChannelCapacities.hpp>
#include <bus/IChannelFactory.hpp>
#include <bus/inproc/InProcessTransportChannel.hpp>

namespace pulse::bus {

template <ChannelCapacities Caps>
    requires(Caps.isValid())
class InProcessChannelFactory final : public IChannelFactory {
public:
    UPtrOrderChannel createOrderChannel() const override {
        return std::make_unique<InProcessTransportChannel<proto::OrderMessage, Caps.order>>();
    }

    UPtrEventChannel createEventChannel() const override {
        return std::make_unique<InProcessTransportChannel<proto::EngineEvent, Caps.event>>();
    }

    UPtrCommandChannel createCommandChannel() const override {
        return std::make_unique<InProcessTransportChannel<proto::FeedCommand, Caps.command>>();
    }
};

} // namespace pulse::bus
