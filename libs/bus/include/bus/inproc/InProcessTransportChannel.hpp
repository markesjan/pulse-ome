/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  InProcessTransportChannel.hpp
 * @brief Definition of in-process transport channel.
 */

#pragma once

#include <atomic>
#include <bit>
#include <cstddef>
#include <memory>

#include <bus/Backoff.hpp>
#include <bus/ITransportChannel.hpp>
#include <bus/SpscRingBuffer.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T, std::size_t Capacity>
    requires(std::has_single_bit(Capacity))
class InProcessTransportChannel final : public ITransportChannel<T> {
public:
    InProcessTransportChannel() : ringBuffer{std::make_unique<SpscRingBuffer<T, Capacity>>()} {}

    [[nodiscard]] bool tryPush(const T& item) noexcept override {
        if (isClosed()) [[unlikely]]
            return false;

        return ringBuffer->tryPush(item);
    }

    [[nodiscard]] bool push(const T& item) noexcept override {
        std::size_t spinCount = 0;
        while (!isClosed()) {
            if (ringBuffer->tryPush(item))
                return true;

            backoff(spinCount);
        }
        return false;
    }

    [[nodiscard]] bool tryPop(T& item) noexcept override { return ringBuffer->tryPop(item); }

    [[nodiscard]] bool pop(T& item) noexcept override {
        std::size_t spinCount = 0;
        while (true) {
            if (ringBuffer->tryPop(item))
                return true;

            if (isClosed()) [[unlikely]]
                return ringBuffer->tryPop(item);

            backoff(spinCount);
        }
    }

    void close() noexcept override { closed.store(true, std::memory_order::release); }

    bool isClosed() const noexcept override { return closed.load(std::memory_order::acquire); }

    std::size_t size() const noexcept override { return ringBuffer->size(); }

    std::size_t capacity() const noexcept override { return Capacity; }

    bool empty() const noexcept override { return ringBuffer->empty(); }

private:
    std::unique_ptr<SpscRingBuffer<T, Capacity>> ringBuffer;
    alignas(proto::CACHE_LINE_SIZE) std::atomic<bool> closed{false};

    static_assert(std::atomic<bool>::is_always_lock_free);
};

} // namespace pulse::bus
