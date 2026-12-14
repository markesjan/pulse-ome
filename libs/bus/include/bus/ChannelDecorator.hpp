/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ChannelDecorator.hpp
 * @brief Definition of base transport channel decorator.
 */

#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include <bus/ITransportChannel.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T>
class ChannelDecorator : public ITransportChannel<T> {
public:
    [[nodiscard]] bool tryPush(const T& item) noexcept override { return inner->tryPush(item); }

    [[nodiscard]] bool push(const T& item) noexcept override { return inner->push(item); }

    [[nodiscard]] bool tryPop(T& item) noexcept override { return inner->tryPop(item); }

    [[nodiscard]] bool pop(T& item) noexcept override { return inner->pop(item); }

    void close() noexcept override { inner->close(); }

    bool isClosed() const noexcept override { return inner->isClosed(); }

    std::size_t size() const noexcept override { return inner->size(); }

    std::size_t capacity() const noexcept override { return inner->capacity(); }

    bool empty() const noexcept override { return inner->empty(); }

protected:
    const std::unique_ptr<ITransportChannel<T>> inner;

    explicit ChannelDecorator(std::unique_ptr<ITransportChannel<T>> channel)
        : inner{std::move(channel)} {
        if (!inner)
            throw std::invalid_argument("Wrapped transport channel must not be null");
    }
};

} // namespace pulse::bus
