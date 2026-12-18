/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderIdMapper.hpp
 * @brief Definition of the OrderIdMapper class for mapping external to internal IDs.
 */

#pragma once

#include <unordered_map>
#include <vector>

#include <ome/Types.hpp>

namespace pulse::ome {

class OrderIdMapper {
public:
    explicit OrderIdMapper(std::size_t maxOrders);

    OrderId toInternal(OrderId externalId);
    OrderId toExternal(OrderId internalId) const;

private:
    OrderId nextInternalId;
    std::unordered_map<OrderId, OrderId> externalToInternalId;
    std::vector<OrderId> internalToExternalId;
};

} // namespace pulse::ome
