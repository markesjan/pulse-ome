/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderBook.hpp
 * @brief Definition of the OrderBook class representing the limit order book.
 */

#pragma once

#include <vector>

#include <ome/Order.hpp>
#include <ome/OrderBookLevel.hpp>
#include <ome/PriceBitset.hpp>
#include <ome/PriceLevel.hpp>

namespace pulse::ome {

class OrderBook {
public:
    OrderBook(std::size_t maxOrders, Price maxPrice);

    void insert(const Order& order, Side side);
    void cancelPartial(OrderId orderId, Quantity cancelQty);
    void cancelFull(OrderId orderId);

    void eraseLocation(OrderId orderId);
    Order* bestBid();
    Order* bestAsk();

    std::vector<OrderBookLevel> bookState(std::size_t depth) const;

private:
    std::vector<Order> ordersPool;
    OrderIndex firstFreeIdx;
    std::vector<OrderIndex> locations;

    std::vector<PriceLevel> bids;
    std::vector<PriceLevel> asks;

    PriceBitset bidBits;
    PriceBitset askBits;

    Price currBestBid;
    Price currBestAsk;

    OrderIndex allocateOrder(const Order& order);
    void freeOrder(OrderIndex index);
};

} // namespace pulse::ome
