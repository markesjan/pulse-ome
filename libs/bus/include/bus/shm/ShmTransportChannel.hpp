/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ShmTransportChannel.hpp
 * @brief Definition of POSIX shared memory transport channel.
 */

#pragma once

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <bit>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include <bus/Backoff.hpp>
#include <bus/HardwareClock.hpp>
#include <bus/ITransportChannel.hpp>
#include <bus/shm/SharedRingHeader.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <proto/Types.hpp>

namespace pulse::bus {

template <proto::Transportable T, std::size_t Capacity>
    requires(std::has_single_bit(Capacity))
class ShmTransportChannel final : public ITransportChannel<T> {
public:
    explicit ShmTransportChannel(ShmChannelConfig config)
        : shmName{std::move(config.name)}, openModeValue{config.mode} {
        const bool isValidName = shmName.size() >= 2 && shmName.front() == '/' &&
                                 shmName.find('/', 1) == std::string::npos;
        if (!isValidName) {
            throw std::invalid_argument(
                "Shared memory name must start with '/' and contain no additional '/'");
        }

        if (openModeValue == ShmOpenMode::Create)
            createSegment();
        else
            attachSegment();

        if (config.lockMemory)
            memoryLocked = (::mlock(segment, SEGMENT_SIZE) == 0);
    }

    ~ShmTransportChannel() override {
        if (openModeValue == ShmOpenMode::Create) {
            segment->header.closed.store(true, std::memory_order::release);
            segment->header.engineState.store(proto::EngineState::Stopping,
                                              std::memory_order::release);
        }

        ::munmap(segment, SEGMENT_SIZE);

        if (openModeValue == ShmOpenMode::Create)
            ::shm_unlink(shmName.c_str());
    }

    [[nodiscard]] bool tryPush(const T& item) noexcept override {
        if (isClosed()) [[unlikely]]
            return false;

        return segment->ring.tryPush(item);
    }

    [[nodiscard]] bool push(const T& item) noexcept override {
        std::size_t spinCount = 0;
        while (!isClosed()) {
            if (segment->ring.tryPush(item))
                return true;

            backoff(spinCount);
        }
        return false;
    }

    [[nodiscard]] bool tryPop(T& item) noexcept override { return segment->ring.tryPop(item); }

    [[nodiscard]] bool pop(T& item) noexcept override {
        std::size_t spinCount = 0;
        while (true) {
            if (segment->ring.tryPop(item))
                return true;

            if (isClosed()) [[unlikely]]
                return segment->ring.tryPop(item);

            backoff(spinCount);
        }
    }

    void close() noexcept override {
        segment->header.closed.store(true, std::memory_order::release);
    }

    bool isClosed() const noexcept override {
        return segment->header.closed.load(std::memory_order::acquire);
    }

    std::size_t size() const noexcept override { return segment->ring.size(); }

    std::size_t capacity() const noexcept override { return Capacity; }

    bool empty() const noexcept override { return segment->ring.empty(); }

    const std::string& name() const noexcept { return shmName; }

    ShmOpenMode openMode() const noexcept { return openModeValue; }

    bool isMemoryLocked() const noexcept { return memoryLocked; }

    proto::EngineState engineState() const noexcept {
        return segment->header.engineState.load(std::memory_order::acquire);
    }

    void setEngineState(proto::EngineState state) noexcept {
        segment->header.engineState.store(state, std::memory_order::release);
    }

    proto::CpuCycles heartbeatCycles() const noexcept {
        return segment->header.heartbeatCycles.load(std::memory_order::acquire);
    }

    void updateHeartbeat() noexcept { updateHeartbeat(HardwareClock::readCycles()); }

    void updateHeartbeat(proto::CpuCycles cycles) noexcept {
        segment->header.heartbeatCycles.store(cycles, std::memory_order::release);
    }

    const SharedRingHeader& header() const noexcept { return segment->header; }

private:
    using Segment = SharedRingSegment<T, Capacity>;
    static constexpr std::size_t SEGMENT_SIZE = sizeof(Segment);

    std::string shmName;
    ShmOpenMode openModeValue;
    Segment* segment{nullptr};
    bool memoryLocked{false};

    void createSegment() {
        ::shm_unlink(shmName.c_str());

        const int fd =
            ::shm_open(shmName.c_str(), O_CREAT | O_EXCL | O_RDWR, static_cast<mode_t>(0666));
        if (fd < 0)
            throw std::system_error(errno, std::generic_category(), "shm_open(Create) failed");

        if (::ftruncate(fd, static_cast<off_t>(SEGMENT_SIZE)) != 0) {
            const int savedErrno = errno;
            ::close(fd);
            ::shm_unlink(shmName.c_str());
            throw std::system_error(savedErrno, std::generic_category(), "ftruncate failed");
        }

        void* mapped = ::mmap(nullptr, SEGMENT_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        const int mmapErrno = errno;
        ::close(fd);
        if (mapped == MAP_FAILED) {
            ::shm_unlink(shmName.c_str());
            throw std::system_error(mmapErrno, std::generic_category(), "mmap(Create) failed");
        }

        segment = new (mapped) Segment();
        segment->header.magic = SHM_MAGIC;
        segment->header.version = SHM_PROTOCOL_VERSION;
        segment->header.capacity = Capacity;
        segment->header.elementSize = static_cast<std::uint32_t>(sizeof(T));
        segment->header.elementAlignment = static_cast<std::uint32_t>(alignof(T));
        segment->header.heartbeatCycles.store(HardwareClock::readCycles(),
                                              std::memory_order::relaxed);
        segment->header.closed.store(false, std::memory_order::relaxed);
        segment->header.engineState.store(proto::EngineState::Running, std::memory_order::release);
    }

    void attachSegment() {
        const int fd = ::shm_open(shmName.c_str(), O_RDWR, 0);
        if (fd < 0)
            throw std::system_error(errno, std::generic_category(), "shm_open(Attach) failed");

        struct stat st {};

        if (::fstat(fd, &st) != 0) {
            const int savedErrno = errno;
            ::close(fd);
            throw std::system_error(savedErrno, std::generic_category(), "fstat failed");
        }

        if (st.st_size < 0 || static_cast<std::size_t>(st.st_size) < SEGMENT_SIZE) {
            ::close(fd);
            throw std::runtime_error("Shared memory segment size is smaller than expected");
        }

        void* mapped = ::mmap(nullptr, SEGMENT_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        const int mmapErrno = errno;
        ::close(fd);
        if (mapped == MAP_FAILED)
            throw std::system_error(mmapErrno, std::generic_category(), "mmap(Attach) failed");

        auto* candidate = std::launder(static_cast<Segment*>(mapped));
        const auto state = candidate->header.engineState.load(std::memory_order::acquire);

        if (candidate->header.magic != SHM_MAGIC ||
            candidate->header.version != SHM_PROTOCOL_VERSION ||
            candidate->header.capacity != Capacity ||
            candidate->header.elementSize != static_cast<std::uint32_t>(sizeof(T)) ||
            candidate->header.elementAlignment != static_cast<std::uint32_t>(alignof(T)) ||
            state != proto::EngineState::Running) {
            ::munmap(mapped, SEGMENT_SIZE);
            throw std::runtime_error("Shared memory header validation failed");
        }

        segment = candidate;
    }
};

} // namespace pulse::bus
