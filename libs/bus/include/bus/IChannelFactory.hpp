/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IChannelFactory.hpp
 * @brief Definition of abstract factory interface for transport channels.
 */

#pragma once

#include <memory>

#include <bus/ITransportChannel.hpp>
#include <proto/Commands.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>

namespace pulse::bus {

using UPtrOrderChannel = std::unique_ptr<ITransportChannel<proto::OrderMessage>>;
using UPtrEventChannel = std::unique_ptr<ITransportChannel<proto::EngineEvent>>;
using UPtrCommandChannel = std::unique_ptr<ITransportChannel<proto::FeedCommand>>;

class IChannelFactory {
public:
    virtual ~IChannelFactory() = default;

    IChannelFactory(const IChannelFactory&) = delete;
    IChannelFactory& operator=(const IChannelFactory&) = delete;
    IChannelFactory(IChannelFactory&&) = delete;
    IChannelFactory& operator=(IChannelFactory&&) = delete;

    virtual UPtrOrderChannel createOrderChannel() const = 0;
    virtual UPtrEventChannel createEventChannel() const = 0;
    virtual UPtrCommandChannel createCommandChannel() const = 0;

protected:
    IChannelFactory() = default;
};

} // namespace pulse::bus
