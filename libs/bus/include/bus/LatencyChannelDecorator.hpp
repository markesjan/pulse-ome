/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LatencyChannelDecorator.hpp
 * @brief Definition of latency-measuring transport channel decorator.
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>

#include <bus/ChannelDecorator.hpp>
#include <bus/HardwareClock.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

struct LatencySnapshot {
    std::uint64_t count{0};
    proto::CpuCycles totalCycles{0};
    proto::CpuCycles minCycles{0};
    proto::CpuCycles maxCycles{0};
    proto::CpuCycles lastCycles{0};

    double avgCycles() const noexcept {
        return count == 0 ? 0.0 : static_cast<double>(totalCycles) / static_cast<double>(count);
    }

    std::uint64_t avgNs() const noexcept {
        return count == 0 ? 0ULL : HardwareClock::instance().cyclesToNs(totalCycles / count);
    }

    std::uint64_t minNs() const noexcept { return HardwareClock::instance().cyclesToNs(minCycles); }

    std::uint64_t maxNs() const noexcept { return HardwareClock::instance().cyclesToNs(maxCycles); }

    std::uint64_t lastNs() const noexcept {
        return HardwareClock::instance().cyclesToNs(lastCycles);
    }
};

class LatencyRecorder {
public:
    void record(proto::CpuCycles elapsed) noexcept {
        totalCycles.fetch_add(elapsed, std::memory_order::relaxed);
        lastCycles.store(elapsed, std::memory_order::relaxed);

        proto::CpuCycles currMin = minCycles.load(std::memory_order::relaxed);
        while (elapsed < currMin &&
               !minCycles.compare_exchange_weak(currMin, elapsed, std::memory_order::relaxed,
                                                std::memory_order::relaxed)) {
        }

        proto::CpuCycles currMax = maxCycles.load(std::memory_order::relaxed);
        while (elapsed > currMax &&
               !maxCycles.compare_exchange_weak(currMax, elapsed, std::memory_order::relaxed,
                                                std::memory_order::relaxed)) {
        }

        count.fetch_add(1, std::memory_order::release);
    }

    LatencySnapshot snapshot() const noexcept {
        const std::uint64_t recordedCount = count.load(std::memory_order::acquire);
        if (recordedCount == 0)
            return LatencySnapshot{};

        const proto::CpuCycles rawMin = minCycles.load(std::memory_order::relaxed);
        return LatencySnapshot{
            .count = recordedCount,
            .totalCycles = totalCycles.load(std::memory_order::relaxed),
            .minCycles = rawMin == UNSET_MIN ? 0ULL : rawMin,
            .maxCycles = maxCycles.load(std::memory_order::relaxed),
            .lastCycles = lastCycles.load(std::memory_order::relaxed),
        };
    }

    void reset() noexcept {
        count.store(0, std::memory_order::release);
        totalCycles.store(0, std::memory_order::relaxed);
        minCycles.store(UNSET_MIN, std::memory_order::relaxed);
        maxCycles.store(0, std::memory_order::relaxed);
        lastCycles.store(0, std::memory_order::relaxed);
    }

private:
    static constexpr proto::CpuCycles UNSET_MIN = std::numeric_limits<proto::CpuCycles>::max();

    std::atomic<std::uint64_t> count{0};
    std::atomic<proto::CpuCycles> totalCycles{0};
    std::atomic<proto::CpuCycles> minCycles{UNSET_MIN};
    std::atomic<proto::CpuCycles> maxCycles{0};
    std::atomic<proto::CpuCycles> lastCycles{0};

    static_assert(std::atomic<proto::CpuCycles>::is_always_lock_free);
};

template <proto::Transportable T>
class LatencyChannelDecorator final : public ChannelDecorator<T> {
public:
    explicit LatencyChannelDecorator(std::unique_ptr<ITransportChannel<T>> channel)
        : ChannelDecorator<T>{std::move(channel)} {}

    [[nodiscard]] bool tryPush(const T& item) noexcept override {
        return measure(pushRecorder, [&] { return this->inner->tryPush(item); });
    }

    [[nodiscard]] bool push(const T& item) noexcept override {
        return measure(pushRecorder, [&] { return this->inner->push(item); });
    }

    [[nodiscard]] bool tryPop(T& item) noexcept override {
        return measure(popRecorder, [&] { return this->inner->tryPop(item); });
    }

    [[nodiscard]] bool pop(T& item) noexcept override {
        return measure(popRecorder, [&] { return this->inner->pop(item); });
    }

    LatencySnapshot pushStats() const noexcept { return pushRecorder.snapshot(); }

    LatencySnapshot popStats() const noexcept { return popRecorder.snapshot(); }

    void resetStats() noexcept {
        pushRecorder.reset();
        popRecorder.reset();
    }

private:
    alignas(proto::CACHE_LINE_SIZE) LatencyRecorder pushRecorder{};
    alignas(proto::CACHE_LINE_SIZE) LatencyRecorder popRecorder{};

    template <typename Op>
    static bool measure(LatencyRecorder& recorder, Op&& op) noexcept {
        const proto::CpuCycles start = HardwareClock::startMeasure();
        const bool ok = op();
        const proto::CpuCycles end = HardwareClock::stopMeasure();
        if (ok)
            recorder.record(end >= start ? end - start : 0ULL);
        return ok;
    }
};

} // namespace pulse::bus
