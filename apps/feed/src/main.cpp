/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  main.cpp
 * @brief Entry point of the pulse_feed market data ingestion service.
 */

#include <chrono>
#include <csignal>
#include <exception>
#include <filesystem>
#include <print>
#include <stop_token>
#include <string_view>
#include <thread>
#include <utility>

#include <bus/ChannelCapacities.hpp>
#include <bus/shm/ShmChannelFactory.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <feed/FeedConfig.hpp>
#include <feed/FeedConfigLoader.hpp>
#include <feed/FeedController.hpp>
#include <proto/Commands.hpp>

namespace {

constexpr std::string_view DEFAULT_CONFIG_PATH = "configs/feed/default.json";

volatile std::sig_atomic_t gSignalReceived = 0;

void handleSignal(int /*signal*/) noexcept {
    gSignalReceived = 1;
}

void printUsage() {
    std::print(
        "Usage: pulse_feed [config.json]\n\n"
        "If no config path is provided, loads 'configs/feed/default.json' when present,\n"
        "otherwise starts with default synthetic configuration in Stopped state.\n");
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const pulse::feed::FeedConfigLoader configLoader;
        pulse::feed::FeedConfig cfg;

        if (argc == 1) {
            if (std::filesystem::exists(DEFAULT_CONFIG_PATH))
                cfg = configLoader.loadFromFile(DEFAULT_CONFIG_PATH);
            else
                cfg = configLoader.parse("{}");
        } else if (argc == 2) {
            const std::string_view arg{argv[1]};
            if (arg == "-h" || arg == "--help") {
                printUsage();
                return 0;
            }
            cfg = configLoader.loadFromFile(arg);
        } else {
            printUsage();
            return 1;
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        auto strategy = cfg.source->createStrategy();

        const pulse::bus::ShmChannelFactory<pulse::bus::DEFAULT_CHANNEL_CAPACITIES> attachFactory{
            pulse::bus::ShmOpenMode::Attach, cfg.lockMemory};
        const pulse::bus::ShmChannelFactory<pulse::bus::DEFAULT_CHANNEL_CAPACITIES> createFactory{
            pulse::bus::ShmOpenMode::Create, cfg.lockMemory};

        auto orderChannel = attachFactory.createOrderChannel();
        auto commandChannel = createFactory.createCommandChannel();

        pulse::feed::FeedController controller{std::move(strategy), std::move(orderChannel),
                                               std::move(commandChannel)};

        if (cfg.speed > 0.0) {
            controller.applyCommand(pulse::proto::FeedCommand{
                .action = pulse::proto::FeedAction::SetSpeed,
                .speedMultiplier = cfg.speed,
            });
        }

        if (cfg.autoPlay) {
            controller.applyCommand(pulse::proto::FeedCommand{
                .action = pulse::proto::FeedAction::Play,
            });
        }

        std::stop_source feedStop;
        std::jthread signalWatcher{[&feedStop](std::stop_token watcherStop) {
            while (!watcherStop.stop_requested()) {
                if (gSignalReceived != 0) {
                    feedStop.request_stop();
                    return;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        }};

        controller.run(feedStop.get_token());
        return 0;
    } catch (const std::exception& ex) {
        std::println(stderr, "Error: {}", ex.what());
        return 1;
    }
}
