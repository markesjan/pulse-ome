/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineService.cpp
 * @brief Implementation of the EngineService class.
 */

#include <ome/EngineService.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>

#include <bus/Backoff.hpp>
#include <bus/HardwareClock.hpp>

namespace pulse::ome {

namespace {

constexpr std::size_t PREALLOCATED_TRADES_CAPACITY = 1'024;

} // namespace

EngineService::EngineService(EngineConfig config,
                             bus::UPtrOrderChannel inChannel,
                             bus::UPtrEventChannel outChannel)
    : cfg{config},
      idMapper{cfg.maxOrders},
      matchingEngine{cfg.maxOrders, cfg.maxPrice},
      inboundChannel{std::move(inChannel)},
      outboundChannel{std::move(outChannel)},
      lastPeriodicPublish{std::chrono::steady_clock::now()} {
    if (!inboundChannel)
        throw std::invalid_argument("Inbound order channel must not be null");
    if (!outboundChannel)
        throw std::invalid_argument("Outbound event channel must not be null");
    if (cfg.maxOrders == 0)
        throw std::invalid_argument("maxOrders must be greater than 0");
    if (cfg.maxPrice == 0)
        throw std::invalid_argument("maxPrice must be greater than 0");

    tradesBuffer.reserve(PREALLOCATED_TRADES_CAPACITY);
}

bool EngineService::pollOnce() {
    OrderMessage msg{};
    if (!inboundChannel->tryPop(msg))
        return false;

    processMessage(msg);
    return true;
}

void EngineService::run(std::stop_token stopToken) {
    publishStatus(lastTimestamp, proto::EngineState::Running);

    std::size_t spinCount = 0;
    while (!stopToken.stop_requested() && !inboundChannel->isClosed()) {
        if (pollOnce()) {
            spinCount = 0;
            if ((processedOrders & 0xFFU) == 0)
                maybePublishPeriodic();
        } else {
            maybePublishPeriodic();
            bus::backoff(spinCount);
        }
    }

    publishStatus(lastTimestamp, proto::EngineState::Stopping);
    outboundChannel->close();
}

void EngineService::publishBookSnapshot(proto::Timestamp timestamp) {
    if (cfg.bookDepth == 0)
        return;

    const auto levels = matchingEngine.bookState(cfg.bookDepth);
    for (std::size_t lvl = 0; lvl < levels.size(); ++lvl) {
        const auto levelIdx = static_cast<proto::LevelIndex>(lvl);
        if (levels[lvl].bidQty > 0) {
            (void)outboundChannel->tryPush(proto::EngineEvent{proto::BookDepthEvent{
                .timestamp = timestamp,
                .price = levels[lvl].bidPrice,
                .totalQty = levels[lvl].bidQty,
                .side = Side::Buy,
                .levelIdx = levelIdx,
            }});
        }
        if (levels[lvl].askQty > 0) {
            (void)outboundChannel->tryPush(proto::EngineEvent{proto::BookDepthEvent{
                .timestamp = timestamp,
                .price = levels[lvl].askPrice,
                .totalQty = levels[lvl].askQty,
                .side = Side::Sell,
                .levelIdx = levelIdx,
            }});
        }
    }
}

void EngineService::publishStatus(proto::Timestamp timestamp, proto::EngineState state) {
    (void)outboundChannel->tryPush(proto::EngineEvent{proto::EngineStatusEvent{
        .timestamp = timestamp,
        .sequenceNumber = processedOrders,
        .ringOccupancy = static_cast<std::uint32_t>(inboundChannel->size()),
        .engineState = state,
    }});
}

std::uint64_t EngineService::processedCount() const noexcept {
    return processedOrders;
}

std::uint64_t EngineService::tradeCount() const noexcept {
    return totalTrades;
}

void EngineService::processMessage(const OrderMessage& externalMsg) {
    OrderId internalId = 0;

    if (externalMsg.action == EventType::New) {
        if (externalMsg.price == 0 || externalMsg.price > cfg.maxPrice || externalMsg.quantity == 0)
            return;

        if (const auto existing = idMapper.findInternal(externalMsg.orderId))
            internalId = *existing;
        else if (idMapper.size() >= cfg.maxOrders)
            return;
        else
            internalId = idMapper.toInternal(externalMsg.orderId);
    } else if (externalMsg.action == EventType::PartialCancel ||
               externalMsg.action == EventType::FullCancel) {
        const auto existing = idMapper.findInternal(externalMsg.orderId);
        if (!existing.has_value()) {
            ++processedOrders;
            lastTimestamp = externalMsg.timestamp;
            return;
        }
        internalId = *existing;
    } else {
        return;
    }

    OrderMessage mappedMsg = externalMsg;
    mappedMsg.orderId = internalId;

    tradesBuffer.clear();
    const proto::CpuCycles startCycles = bus::HardwareClock::startMeasure();
    matchingEngine.processOrder(mappedMsg, tradesBuffer);
    const proto::CpuCycles endCycles = bus::HardwareClock::stopMeasure();

    for (auto& trade : tradesBuffer) {
        trade.makerOrderId = idMapper.toExternal(trade.makerOrderId);
        trade.takerOrderId = idMapper.toExternal(trade.takerOrderId);
        (void)outboundChannel->tryPush(proto::EngineEvent{trade});
    }

    if (cfg.publishLatency) {
        (void)outboundChannel->tryPush(proto::EngineEvent{proto::LatencyTelemetryEvent{
            .timestamp = externalMsg.timestamp,
            .orderId = externalMsg.orderId,
            .engineCycles = endCycles - startCycles,
        }});
    }

    ++processedOrders;
    totalTrades += tradesBuffer.size();
    lastTimestamp = externalMsg.timestamp;
}

void EngineService::maybePublishPeriodic() {
    if (cfg.statusInterval.count() <= 0)
        return;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastPeriodicPublish < cfg.statusInterval)
        return;

    lastPeriodicPublish = now;
    publishBookSnapshot(lastTimestamp);
    publishStatus(lastTimestamp, proto::EngineState::Running);
}

} // namespace pulse::ome
