/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderIdMapper.hpp
 * @brief Definition of the OrderIdMapper class for mapping external to internal IDs.
 */

#pragma once

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

#include <ome/Types.hpp>

namespace pulse::ome {

class OrderIdMapper {
public:
    explicit OrderIdMapper(std::size_t maxOrders);

    OrderId toInternal(OrderId externalId);
    std::optional<OrderId> findInternal(OrderId externalId) const noexcept;
    OrderId toExternal(OrderId internalId) const;

    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;

private:
    std::size_t maxCapacity;
    OrderId nextInternalId{0};
    std::unordered_map<OrderId, OrderId> externalToInternalId;
    std::vector<OrderId> internalToExternalId;
};

} // namespace pulse::ome
