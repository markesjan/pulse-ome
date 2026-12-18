/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderIdMapper.cpp
 * @brief Implementation of the OrderIdMapper class.
 */

#include <ome/OrderIdMapper.hpp>

#include <stdexcept>

namespace pulse::ome {

OrderIdMapper::OrderIdMapper(std::size_t maxOrders) : maxCapacity{maxOrders} {
    externalToInternalId.reserve(maxOrders);
    internalToExternalId.reserve(maxOrders);
}

OrderId OrderIdMapper::toInternal(OrderId externalId) {
    const auto it = externalToInternalId.find(externalId);
    if (it != externalToInternalId.end())
        return it->second;

    if (nextInternalId >= maxCapacity)
        throw std::overflow_error("OrderIdMapper capacity exceeded");

    const OrderId newInternalId = nextInternalId++;
    externalToInternalId.emplace(externalId, newInternalId);
    internalToExternalId.push_back(externalId);

    return newInternalId;
}

std::optional<OrderId> OrderIdMapper::findInternal(OrderId externalId) const noexcept {
    const auto it = externalToInternalId.find(externalId);
    if (it != externalToInternalId.end())
        return it->second;
    return std::nullopt;
}

OrderId OrderIdMapper::toExternal(OrderId internalId) const {
    if (internalId < internalToExternalId.size())
        return internalToExternalId[internalId];

    throw std::out_of_range("Unknown internal order ID");
}

std::size_t OrderIdMapper::size() const noexcept {
    return internalToExternalId.size();
}

std::size_t OrderIdMapper::capacity() const noexcept {
    return maxCapacity;
}

} // namespace pulse::ome
