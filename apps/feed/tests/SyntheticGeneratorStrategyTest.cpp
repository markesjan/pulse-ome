/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticGeneratorStrategyTest.cpp
 * @brief Unit tests for SyntheticGeneratorStrategy.
 */

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

#include <feed/sources/synthetic/SyntheticConfig.hpp>
#include <feed/sources/synthetic/SyntheticGeneratorStrategy.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed::test {

namespace {

bool equalMessage(const proto::OrderMessage& lhs, const proto::OrderMessage& rhs) noexcept {
    return lhs.timestamp == rhs.timestamp && lhs.orderId == rhs.orderId && lhs.price == rhs.price &&
           lhs.quantity == rhs.quantity && lhs.action == rhs.action && lhs.side == rhs.side;
}

} // namespace

TEST(SyntheticGeneratorStrategyTest, RejectsInvalidConfig) {
    SyntheticConfig badCancel;
    badCancel.cancelPercent = 101;
    EXPECT_THROW(SyntheticGeneratorStrategy{badCancel}, std::invalid_argument);

    SyntheticConfig badPrice;
    badPrice.basePrice = 0;
    EXPECT_THROW(SyntheticGeneratorStrategy{badPrice}, std::invalid_argument);

    SyntheticConfig badStdDevZero;
    badStdDevZero.stdDev = 0.0;
    EXPECT_THROW(SyntheticGeneratorStrategy{badStdDevZero}, std::invalid_argument);

    SyntheticConfig badStdDevNeg;
    badStdDevNeg.stdDev = -2.5;
    EXPECT_THROW(SyntheticGeneratorStrategy{badStdDevNeg}, std::invalid_argument);
}

TEST(SyntheticGeneratorStrategyTest, ZeroMaxOrdersImmediatelyExhausted) {
    SyntheticConfig cfg;
    cfg.maxOrders = 0;
    SyntheticGeneratorStrategy strategy{cfg};

    EXPECT_TRUE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());
}

TEST(SyntheticGeneratorStrategyTest, GeneratesExactCountThenExhausts) {
    SyntheticConfig cfg;
    cfg.maxOrders = 25;
    SyntheticGeneratorStrategy strategy{cfg};

    std::size_t count = 0;
    while (strategy.next().has_value())
        ++count;

    EXPECT_EQ(count, 25U);
    EXPECT_TRUE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());
}

TEST(SyntheticGeneratorStrategyTest, UnboundedStreamGeneratesBeyondActiveWindowWithoutExhausting) {
    SyntheticConfig cfg;
    cfg.maxOrders = std::nullopt;
    cfg.cancelPercent = 10;
    SyntheticGeneratorStrategy strategy{cfg};

    for (std::size_t i = 0; i < 500; ++i) {
        EXPECT_FALSE(strategy.isExhausted());
        EXPECT_TRUE(strategy.next().has_value());
    }

    EXPECT_FALSE(strategy.isExhausted());
}

TEST(SyntheticGeneratorStrategyTest, SameSeedProducesIdenticalSequence) {
    SyntheticConfig cfg;
    cfg.seed = 12345;
    cfg.maxOrders = 100;
    cfg.cancelPercent = 20;

    SyntheticGeneratorStrategy s1{cfg};
    SyntheticGeneratorStrategy s2{cfg};

    for (std::size_t i = 0; i < 100; ++i) {
        const auto m1 = s1.next();
        const auto m2 = s2.next();
        ASSERT_TRUE(m1.has_value());
        ASSERT_TRUE(m2.has_value());
        EXPECT_TRUE(equalMessage(*m1, *m2));
    }
}

TEST(SyntheticGeneratorStrategyTest, ResetReproducesExactSameSequence) {
    SyntheticConfig cfg;
    cfg.seed = 777;
    cfg.maxOrders = 50;
    cfg.cancelPercent = 25;
    SyntheticGeneratorStrategy strategy{cfg};

    std::vector<proto::OrderMessage> firstRun;
    firstRun.reserve(37);
    for (std::size_t i = 0; i < 37; ++i) {
        const auto msg = strategy.next();
        ASSERT_TRUE(msg.has_value());
        firstRun.push_back(*msg);
    }

    strategy.reset();
    EXPECT_FALSE(strategy.isExhausted());

    for (std::size_t i = 0; i < 37; ++i) {
        const auto msg = strategy.next();
        ASSERT_TRUE(msg.has_value());
        EXPECT_TRUE(equalMessage(firstRun[i], *msg));
    }
}

TEST(SyntheticGeneratorStrategyTest, ZeroCancelPercentProducesOnlyNewOrders) {
    SyntheticConfig cfg;
    cfg.maxOrders = 200;
    cfg.cancelPercent = 0;
    SyntheticGeneratorStrategy strategy{cfg};

    while (const auto msg = strategy.next())
        EXPECT_EQ(msg->action, proto::OrderAction::New);
}

TEST(SyntheticGeneratorStrategyTest, PositiveCancelPercentProducesBothCancelTypes) {
    SyntheticConfig cfg;
    cfg.maxOrders = 1'000;
    cfg.cancelPercent = 50;
    SyntheticGeneratorStrategy strategy{cfg};

    bool hasPartial = false;
    bool hasFull = false;
    while (const auto msg = strategy.next()) {
        if (msg->action == proto::OrderAction::PartialCancel) {
            hasPartial = true;
            EXPECT_GT(msg->quantity, 0U);
        } else if (msg->action == proto::OrderAction::FullCancel) {
            hasFull = true;
            EXPECT_EQ(msg->quantity, 0U);
        }
    }

    EXPECT_TRUE(hasPartial);
    EXPECT_TRUE(hasFull);
}

TEST(SyntheticGeneratorStrategyTest, TimestampsStrictlyIncreasingAndPricesAtLeastOne) {
    SyntheticConfig cfg;
    cfg.maxOrders = 500;
    cfg.cancelPercent = 0;
    cfg.basePrice = 5;
    cfg.meanOffset = 14.0;
    cfg.stdDev = 8.0;
    SyntheticGeneratorStrategy strategy{cfg};

    proto::Timestamp prevTs = 0;
    while (const auto msg = strategy.next()) {
        EXPECT_GT(msg->timestamp, prevTs);
        EXPECT_GE(msg->price, 1U);
        prevTs = msg->timestamp;
    }
}

} // namespace pulse::feed::test
