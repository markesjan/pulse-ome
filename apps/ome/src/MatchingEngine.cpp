/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  MatchingEngine.cpp
 * @brief Implementation of the MatchingEngine class.
 */

#include <ome/MatchingEngine.hpp>

namespace pulse::ome {

MatchingEngine::MatchingEngine(std::size_t maxOrders, Price maxPrice)
    : orderBook(maxOrders, maxPrice), tradeIdCnt(0) {}

void MatchingEngine::processOrder(const OrderMessage& orderMsg,
                                  std::vector<proto::TradeEvent>& trades) {
    switch (orderMsg.action) {
        case EventType::New:
            orderMsg.side == Side::Buy ? processBuyOrder(orderMsg, trades)
                                       : processSellOrder(orderMsg, trades);
            break;

        case EventType::PartialCancel:
            orderBook.cancelPartial(orderMsg.orderId, orderMsg.quantity);
            break;

        case EventType::FullCancel:
            orderBook.cancelFull(orderMsg.orderId);
            break;

        default:
            break;
    }
}

void MatchingEngine::processBuyOrder(const OrderMessage& orderMsg,
                                     std::vector<proto::TradeEvent>& trades) {
    Quantity remainingQty = orderMsg.quantity;

    while (remainingQty > 0) {
        Order* bestAsk = orderBook.bestAsk();

        if (!bestAsk || orderMsg.price < bestAsk->price)
            break;

        Quantity tradeQty = std::min(remainingQty, bestAsk->quantity);

        trades.emplace_back(proto::TradeEvent{
            .timestamp = orderMsg.timestamp,
            .tradeId = tradeIdCnt++,
            .makerOrderId = bestAsk->orderId,
            .takerOrderId = orderMsg.orderId,
            .price = bestAsk->price,
            .quantity = tradeQty,
            .takerSide = Side::Buy,
        });

        remainingQty -= tradeQty;
        bestAsk->quantity -= tradeQty;

        if (bestAsk->quantity == 0)
            orderBook.eraseLocation(bestAsk->orderId);
    }

    if (remainingQty > 0) {
        orderBook.insert(Order{.timestamp = orderMsg.timestamp,
                               .orderId = orderMsg.orderId,
                               .price = orderMsg.price,
                               .quantity = remainingQty,
                               .nextOrderIdx = INVALID_INDEX},
                         Side::Buy);
    }
}

void MatchingEngine::processSellOrder(const OrderMessage& orderMsg,
                                      std::vector<proto::TradeEvent>& trades) {
    Quantity remainingQty = orderMsg.quantity;

    while (remainingQty > 0) {
        Order* bestBid = orderBook.bestBid();

        if (!bestBid || orderMsg.price > bestBid->price)
            break;

        Quantity tradeQty = std::min(remainingQty, bestBid->quantity);

        trades.emplace_back(proto::TradeEvent{
            .timestamp = orderMsg.timestamp,
            .tradeId = tradeIdCnt++,
            .makerOrderId = bestBid->orderId,
            .takerOrderId = orderMsg.orderId,
            .price = bestBid->price,
            .quantity = tradeQty,
            .takerSide = Side::Sell,
        });

        remainingQty -= tradeQty;
        bestBid->quantity -= tradeQty;

        if (bestBid->quantity == 0)
            orderBook.eraseLocation(bestBid->orderId);
    }

    if (remainingQty > 0) {
        orderBook.insert(Order{.timestamp = orderMsg.timestamp,
                               .orderId = orderMsg.orderId,
                               .price = orderMsg.price,
                               .quantity = remainingQty,
                               .nextOrderIdx = INVALID_INDEX},
                         Side::Sell);
    }
}

std::vector<OrderBookLevel> MatchingEngine::bookState(std::size_t depth) const {
    return orderBook.bookState(depth);
}

} // namespace pulse::ome
