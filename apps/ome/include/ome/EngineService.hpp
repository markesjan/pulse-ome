/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineService.hpp
 * @brief Definition of EngineService coordinating inbound orders, matching, and outbound events.
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <stop_token>
#include <vector>

#include <bus/IChannelFactory.hpp>
#include <ome/EngineConfig.hpp>
#include <ome/MatchingEngine.hpp>
#include <ome/OrderIdMapper.hpp>
#include <proto/Events.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::ome {

class EngineService {
public:
    EngineService(EngineConfig config,
                  bus::UPtrOrderChannel inChannel,
                  bus::UPtrEventChannel outChannel);

    EngineService(const EngineService&) = delete;
    EngineService& operator=(const EngineService&) = delete;
    EngineService(EngineService&&) = delete;
    EngineService& operator=(EngineService&&) = delete;

    bool pollOnce();
    void run(std::stop_token stopToken);

    void publishBookSnapshot(proto::Timestamp timestamp);
    void publishStatus(proto::Timestamp timestamp, proto::EngineState state);

    std::uint64_t processedCount() const noexcept;
    std::uint64_t tradeCount() const noexcept;

private:
    EngineConfig cfg;
    OrderIdMapper idMapper;
    MatchingEngine matchingEngine;
    bus::UPtrOrderChannel inboundChannel;
    bus::UPtrEventChannel outboundChannel;
    std::vector<proto::TradeEvent> tradesBuffer;
    std::uint64_t processedOrders{0};
    std::uint64_t totalTrades{0};
    proto::Timestamp lastTimestamp{0};
    std::chrono::steady_clock::time_point lastPeriodicPublish;

    void processMessage(const proto::OrderMessage& externalMsg);
    void maybePublishPeriodic();
};

} // namespace pulse::ome
