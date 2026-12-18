/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  MatchingEngine.hpp
 * @brief Definition of the MatchingEngine class, which manages order matching and trade execution.
 */

#pragma once

#include <vector>

#include <ome/Order.hpp>
#include <ome/OrderBook.hpp>
#include <proto/Events.hpp>

namespace pulse::ome {

class MatchingEngine {
public:
    MatchingEngine(std::size_t maxOrders, Price maxPrice);
    void processOrder(const OrderMessage& orderMsg, std::vector<proto::TradeEvent>& trades);
    std::vector<OrderBookLevel> bookState(std::size_t depth) const;

private:
    OrderBook orderBook;
    TradeId tradeIdCnt;

    void processBuyOrder(const OrderMessage& orderMsg, std::vector<proto::TradeEvent>& trades);
    void processSellOrder(const OrderMessage& orderMsg, std::vector<proto::TradeEvent>& trades);
};

} // namespace pulse::ome
