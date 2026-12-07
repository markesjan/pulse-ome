/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  InProcessTransportChannel.hpp
 * @brief Definition of in-process transport channel.
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <memory>

#include <bus/SpscRingBuffer.hpp>
#include <bus/channel/ITransportChannel.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T, std::size_t Capacity>
class InProcessTransportChannel final : public ITransportChannel<T> {
public:
    InProcessTransportChannel();

    [[nodiscard]] bool tryPush(const T& item) noexcept override;
    [[nodiscard]] bool push(const T& item) noexcept override;
    [[nodiscard]] bool tryPop(T& item) noexcept override;
    [[nodiscard]] bool pop(T& item) noexcept override;

    void close() noexcept override;
    [[nodiscard]] bool isClosed() const noexcept override;
    [[nodiscard]] std::size_t size() const noexcept override;
    [[nodiscard]] std::size_t capacity() const noexcept override;
    [[nodiscard]] bool empty() const noexcept override;

private:
    std::unique_ptr<SpscRingBuffer<T, Capacity>> ringBuffer;
    alignas(proto::CACHE_LINE_SIZE) std::atomic<bool> closed{false};
};

} // namespace pulse::bus
