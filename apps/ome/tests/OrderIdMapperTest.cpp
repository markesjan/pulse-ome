/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  OrderIdMapperTest.cpp
 * @brief Unit tests for the OrderIdMapper class.
 */

#include <gtest/gtest.h>

#include <stdexcept>

#include <ome/OrderIdMapper.hpp>

namespace pulse::ome {

TEST(OrderIdMapperTest, MapsZeroBasedAndRoundTripsExternalIds) {
    OrderIdMapper mapper{4};
    EXPECT_EQ(mapper.size(), 0U);
    EXPECT_EQ(mapper.capacity(), 4U);
    EXPECT_FALSE(mapper.findInternal(1001).has_value());

    const OrderId i0 = mapper.toInternal(1001);
    const OrderId i1 = mapper.toInternal(5005);

    EXPECT_EQ(i0, 0ULL);
    EXPECT_EQ(i1, 1ULL);
    EXPECT_EQ(mapper.size(), 2U);

    EXPECT_EQ(mapper.toInternal(1001), 0ULL);
    EXPECT_EQ(mapper.findInternal(5005), 1ULL);

    EXPECT_EQ(mapper.toExternal(0), 1001ULL);
    EXPECT_EQ(mapper.toExternal(1), 5005ULL);
}

TEST(OrderIdMapperTest, ThrowsOnCapacityOverflowAndUnknownInternalId) {
    OrderIdMapper mapper{2};
    EXPECT_EQ(mapper.toInternal(10), 0ULL);
    EXPECT_EQ(mapper.toInternal(20), 1ULL);
    EXPECT_THROW(mapper.toInternal(30), std::overflow_error);
    EXPECT_THROW((void)mapper.toExternal(2), std::out_of_range);
}

} // namespace pulse::ome
