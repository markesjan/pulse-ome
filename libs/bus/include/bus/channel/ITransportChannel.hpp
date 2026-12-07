/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ITransportChannel.hpp
 * @brief Definition of abstract transport channel interface.
 */

#pragma once

#include <cstddef>

#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T>
class ITransportChannel {
public:
    virtual ~ITransportChannel() = default;

    ITransportChannel(const ITransportChannel&) = delete;
    ITransportChannel& operator=(const ITransportChannel&) = delete;
    ITransportChannel(ITransportChannel&&) = delete;
    ITransportChannel& operator=(ITransportChannel&&) = delete;

    [[nodiscard]] virtual bool tryPush(const T& item) noexcept = 0;
    [[nodiscard]] virtual bool push(const T& item) noexcept = 0;
    [[nodiscard]] virtual bool tryPop(T& item) noexcept = 0;
    [[nodiscard]] virtual bool pop(T& item) noexcept = 0;

    virtual void close() noexcept = 0;
    [[nodiscard]] virtual bool isClosed() const noexcept = 0;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual std::size_t capacity() const noexcept = 0;
    [[nodiscard]] virtual bool empty() const noexcept = 0;

protected:
    ITransportChannel() = default;
};

} // namespace pulse::bus
