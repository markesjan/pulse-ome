/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  main.cpp
 * @brief Entry point of the pulse_ome matching engine daemon.
 */

#include <pthread.h>
#include <sys/mman.h>

#include <chrono>
#include <csignal>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <print>
#include <stop_token>
#include <string_view>
#include <thread>
#include <utility>

#include <bus/ChannelCapacities.hpp>
#include <bus/HardwareClock.hpp>
#include <bus/shm/ShmChannelFactory.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <ome/EngineConfig.hpp>
#include <ome/EngineConfigLoader.hpp>
#include <ome/EngineService.hpp>

namespace {

constexpr std::string_view DEFAULT_CONFIG_PATH = "configs/ome/default.json";

volatile std::sig_atomic_t gSignalReceived = 0;

void handleSignal(int /*signal*/) noexcept {
    gSignalReceived = 1;
}

void printUsage() {
    std::print(
        "Usage: pulse_ome [config.json]\n\n"
        "If no config path is provided, loads 'configs/ome/default.json' when present,\n"
        "otherwise starts with default EngineConfig.\n");
}

void applyIsolation(const pulse::ome::EngineConfig& cfg) {
    if (cfg.lockMemory) {
        if (::mlockall(MCL_CURRENT | MCL_FUTURE) != 0)
            std::println(stderr, "Warning: Failed to lock process memory");
    }

    if (cfg.cpuCore >= 0) {
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(static_cast<std::size_t>(cfg.cpuCore), &cpuset);

        if (::pthread_setaffinity_np(::pthread_self(), sizeof(cpu_set_t), &cpuset) != 0)
            std::println(stderr, "Warning: Failed to pin engine thread to core {}", cfg.cpuCore);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        pulse::ome::EngineConfig cfg;

        if (argc == 1) {
            if (std::filesystem::exists(DEFAULT_CONFIG_PATH))
                cfg = pulse::ome::EngineConfigLoader::loadFromFile(DEFAULT_CONFIG_PATH);
        } else if (argc == 2) {
            const std::string_view arg{argv[1]};
            if (arg == "-h" || arg == "--help") {
                printUsage();
                return 0;
            }
            cfg = pulse::ome::EngineConfigLoader::loadFromFile(arg);
        } else {
            printUsage();
            return 1;
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        (void)pulse::bus::HardwareClock::instance();
        applyIsolation(cfg);

        const pulse::bus::ShmChannelFactory<pulse::bus::DEFAULT_CHANNEL_CAPACITIES> shmFactory{
            pulse::bus::ShmOpenMode::Create, cfg.lockMemory};

        auto inboundChannel = shmFactory.createOrderChannel();
        auto outboundChannel = shmFactory.createEventChannel();

        pulse::ome::EngineService service{cfg, std::move(inboundChannel),
                                          std::move(outboundChannel)};

        std::stop_source engineStop;
        std::jthread signalWatcher{[&engineStop](std::stop_token watcherStop) {
            while (!watcherStop.stop_requested()) {
                if (gSignalReceived != 0) {
                    engineStop.request_stop();
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        }};

        service.run(engineStop.get_token());
        return 0;
    } catch (const std::exception& ex) {
        std::println(stderr, "Error: {}", ex.what());
        return 1;
    }
}
