/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  TimeoutChannelDecorator.hpp
 * @brief Definition of timeout-enforcing transport channel decorator.
 */

#pragma once

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>

#include <bus/Backoff.hpp>
#include <bus/ChannelDecorator.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T>
class TimeoutChannelDecorator final : public ChannelDecorator<T> {
public:
    TimeoutChannelDecorator(std::unique_ptr<ITransportChannel<T>> channel,
                            std::chrono::nanoseconds pushTimeout,
                            std::chrono::nanoseconds popTimeout)
        : ChannelDecorator<T>{std::move(channel)},
          pushTimeoutNs{pushTimeout},
          popTimeoutNs{popTimeout} {
        if (pushTimeout < std::chrono::nanoseconds::zero() ||
            popTimeout < std::chrono::nanoseconds::zero()) {
            throw std::invalid_argument("Channel timeouts must be non-negative");
        }
    }

    TimeoutChannelDecorator(std::unique_ptr<ITransportChannel<T>> channel,
                            std::chrono::nanoseconds timeout)
        : TimeoutChannelDecorator{std::move(channel), timeout, timeout} {}

    [[nodiscard]] bool push(const T& item) noexcept override {
        if (this->inner->tryPush(item))
            return true;

        const auto deadline = std::chrono::steady_clock::now() + pushTimeoutNs;
        std::size_t spinCount = 0;
        while (!this->inner->isClosed()) {
            if (std::chrono::steady_clock::now() >= deadline) {
                pushTimeouts.fetch_add(1, std::memory_order::relaxed);
                return false;
            }

            backoff(spinCount);
            if (this->inner->tryPush(item))
                return true;
        }
        return false;
    }

    [[nodiscard]] bool pop(T& item) noexcept override {
        if (this->inner->tryPop(item))
            return true;

        const auto deadline = std::chrono::steady_clock::now() + popTimeoutNs;
        std::size_t spinCount = 0;
        while (true) {
            if (this->inner->isClosed()) [[unlikely]]
                return this->inner->tryPop(item);

            if (std::chrono::steady_clock::now() >= deadline) {
                popTimeouts.fetch_add(1, std::memory_order::relaxed);
                return false;
            }

            backoff(spinCount);
            if (this->inner->tryPop(item))
                return true;
        }
    }

    std::uint64_t pushTimeoutCount() const noexcept {
        return pushTimeouts.load(std::memory_order::relaxed);
    }

    std::uint64_t popTimeoutCount() const noexcept {
        return popTimeouts.load(std::memory_order::relaxed);
    }

    void resetTimeoutCounts() noexcept {
        pushTimeouts.store(0, std::memory_order::relaxed);
        popTimeouts.store(0, std::memory_order::relaxed);
    }

private:
    std::chrono::nanoseconds pushTimeoutNs;
    std::chrono::nanoseconds popTimeoutNs;
    alignas(proto::CACHE_LINE_SIZE) std::atomic<std::uint64_t> pushTimeouts{0};
    alignas(proto::CACHE_LINE_SIZE) std::atomic<std::uint64_t> popTimeouts{0};

    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);
};

} // namespace pulse::bus
