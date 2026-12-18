/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticStressTest.cpp
 * @brief Integration tests using synthetic order generation to stress test the matching engine.
 */

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include <feed/sources/synthetic/SyntheticConfig.hpp>
#include <feed/sources/synthetic/SyntheticGeneratorStrategy.hpp>
#include <ome/MatchingEngine.hpp>

namespace pulse::ome {

namespace {

std::vector<OrderMessage> generateOrders(std::uint32_t seed,
                                         std::size_t count,
                                         std::uint8_t cancelPercent,
                                         Price basePrice,
                                         double meanOffset,
                                         double stdDev) {
    feed::SyntheticConfig cfg;
    cfg.seed = seed;
    cfg.maxOrders = count;
    cfg.cancelPercent = cancelPercent;
    cfg.basePrice = basePrice;
    cfg.meanOffset = meanOffset;
    cfg.stdDev = stdDev;

    feed::SyntheticGeneratorStrategy strategy{cfg};
    std::vector<OrderMessage> orders;
    orders.reserve(count);
    while (const auto msg = strategy.next())
        orders.push_back(*msg);
    return orders;
}

} // namespace

class SyntheticStressTest : public testing::Test {
protected:
    MatchingEngine matchingEngine{150'000, 20'000};
    std::vector<proto::TradeEvent> trades;

    void SetUp() override { trades.reserve(100'000); }
};

TEST_F(SyntheticStressTest, DefaultGeneratorSetup) {
    const auto orders = generateOrders(42, 100'000, 20, 10'000, 14.0, 8.0);
    ASSERT_EQ(orders.size(), 100'000) << "Generated unexpected amount of orders";

    for (std::size_t i = 0; i < orders.size(); ++i) {
        matchingEngine.processOrder(orders[i], trades);

        const auto bookState = matchingEngine.bookState(1);
        if (bookState.empty())
            continue;

        const auto& top = bookState[0];

        ASSERT_GE(top.askQty, 0) << "Ask quantity underflow (index: " << i << ")";
        ASSERT_GE(top.bidQty, 0) << "Bid quantity underflow (index: " << i << ")";

        if (top.askQty > 0 && top.bidQty > 0) {
            ASSERT_GT(top.askPrice, top.bidPrice) << "Unexecuted trade (index: " << i << ")";
        }
    }

    ASSERT_GT(trades.size(), 0) << "Zero trades were executed";
}

TEST_F(SyntheticStressTest, ZeroCancels) {
    const auto orders = generateOrders(42, 100'000, 0, 10'000, 14.0, 8.0);
    ASSERT_EQ(orders.size(), 100'000) << "Generated unexpected amount of orders";

    for (std::size_t i = 0; i < orders.size(); ++i) {
        matchingEngine.processOrder(orders[i], trades);

        const auto bookState = matchingEngine.bookState(1);
        if (bookState.empty())
            continue;

        const auto& top = bookState[0];

        ASSERT_GE(top.askQty, 0) << "Ask quantity underflow (index: " << i << ")";
        ASSERT_GE(top.bidQty, 0) << "Bid quantity underflow (index: " << i << ")";

        if (top.askQty > 0 && top.bidQty > 0) {
            ASSERT_GT(top.askPrice, top.bidPrice) << "Unexecuted trade (index: " << i << ")";
        }
    }

    ASSERT_GT(trades.size(), 0) << "Zero trades were executed";
}

TEST_F(SyntheticStressTest, HighCancels) {
    const auto orders = generateOrders(42, 100'000, 80, 10'000, 14.0, 8.0);
    ASSERT_EQ(orders.size(), 100'000) << "Generated unexpected amount of orders";

    for (std::size_t i = 0; i < orders.size(); ++i) {
        matchingEngine.processOrder(orders[i], trades);

        const auto bookState = matchingEngine.bookState(1);
        if (bookState.empty())
            continue;

        const auto& top = bookState[0];

        ASSERT_GE(top.askQty, 0) << "Ask quantity underflow (index: " << i << ")";
        ASSERT_GE(top.bidQty, 0) << "Bid quantity underflow (index: " << i << ")";

        if (top.askQty > 0 && top.bidQty > 0) {
            ASSERT_GT(top.askPrice, top.bidPrice) << "Unexecuted trade (index: " << i << ")";
        }
    }

    ASSERT_GT(trades.size(), 0) << "Zero trades were executed";
}

} // namespace pulse::ome
