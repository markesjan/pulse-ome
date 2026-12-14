/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SharedRingHeader.hpp
 * @brief Definition of shared memory ring buffer header and segment.
 */

#pragma once

#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <bus/SpscRingBuffer.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

inline constexpr std::uint32_t SHM_MAGIC = 0x50554C53U;
inline constexpr std::uint32_t SHM_PROTOCOL_VERSION = 1U;

struct alignas(proto::CACHE_LINE_SIZE) SharedRingHeader {
    std::uint32_t magic{0};
    std::uint32_t version{0};
    std::uint64_t capacity{0};
    std::uint32_t elementSize{0};
    std::uint32_t elementAlignment{0};
    std::atomic<proto::EngineState> engineState{proto::EngineState::Offline};
    std::atomic<bool> closed{false};
    std::atomic<proto::CpuCycles> heartbeatCycles{0};
};

static_assert(sizeof(SharedRingHeader) == proto::CACHE_LINE_SIZE);
static_assert(alignof(SharedRingHeader) == proto::CACHE_LINE_SIZE);
static_assert(std::is_standard_layout_v<SharedRingHeader>);
static_assert(std::is_trivially_destructible_v<SharedRingHeader>);
static_assert(std::atomic<proto::EngineState>::is_always_lock_free);
static_assert(std::atomic<bool>::is_always_lock_free);
static_assert(std::atomic<proto::CpuCycles>::is_always_lock_free);

template <proto::Transportable T, std::size_t Capacity>
    requires(std::has_single_bit(Capacity))
struct alignas(proto::CACHE_LINE_SIZE) SharedRingSegment {
    SharedRingHeader header{};
    SpscRingBuffer<T, Capacity> ring{};

    static_assert(std::is_trivially_destructible_v<SpscRingBuffer<T, Capacity>>);
};

} // namespace pulse::bus
