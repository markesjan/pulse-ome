/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticGeneratorStrategy.cpp
 * @brief Implementation of the SyntheticGeneratorStrategy class.
 */

#include <feed/sources/synthetic/SyntheticGeneratorStrategy.hpp>

#include <algorithm>
#include <stdexcept>

namespace pulse::feed {

SyntheticGeneratorStrategy::SyntheticGeneratorStrategy()
    : SyntheticGeneratorStrategy{SyntheticConfig{}} {}

SyntheticGeneratorStrategy::SyntheticGeneratorStrategy(SyntheticConfig config)
    : cfg{config},
      rng{cfg.seed},
      buyPriceDist{static_cast<double>(cfg.basePrice) - cfg.meanOffset, cfg.stdDev},
      sellPriceDist{static_cast<double>(cfg.basePrice) + cfg.meanOffset, cfg.stdDev} {
    if (cfg.cancelPercent > 100)
        throw std::invalid_argument("cancelPercent must be in [0, 100]");
    if (cfg.basePrice == 0)
        throw std::invalid_argument("basePrice must be greater than 0");
    if (cfg.stdDev <= 0.0)
        throw std::invalid_argument("stdDev must be greater than 0");
}

std::optional<proto::OrderMessage> SyntheticGeneratorStrategy::next() {
    if (isExhausted())
        return std::nullopt;

    ++generatedCount;
    currTimestamp += 1'000'000;

    if (eventDist(rng) <= static_cast<int>(cfg.cancelPercent) && !activeOrders.empty()) {
        std::uniform_int_distribution<std::size_t> recentDist{0, activeOrders.size() - 1};
        const std::size_t cancelIdx = recentDist(rng);
        const ActiveOrder orderToCancel = activeOrders[cancelIdx];

        const int rawCancelType = cancelTypeDist(rng);
        const proto::OrderAction cancelAction =
            rawCancelType == 3 ? proto::OrderAction::FullCancel : proto::OrderAction::PartialCancel;

        proto::Quantity cancelQty = 0;
        if (cancelAction == proto::OrderAction::FullCancel) {
            activeOrders[cancelIdx] = activeOrders.back();
            activeOrders.pop_back();
        } else
            cancelQty = partialQtyDist(rng);

        return proto::OrderMessage{
            .timestamp = currTimestamp,
            .orderId = orderToCancel.id,
            .price = 0,
            .quantity = cancelQty,
            .action = cancelAction,
            .side = orderToCancel.side,
        };
    }

    const proto::Side side = sideDist(rng) == 0 ? proto::Side::Buy : proto::Side::Sell;
    const double rawPrice = side == proto::Side::Buy ? buyPriceDist(rng) : sellPriceDist(rng);
    const auto price = static_cast<proto::Price>(std::max(1.0, rawPrice));
    const proto::Quantity quantity = quantityDist(rng);

    if (activeOrders.size() == MAX_ACTIVE_ORDERS)
        activeOrders.pop_front();
    activeOrders.push_back(ActiveOrder{nextOrderId, side});

    return proto::OrderMessage{
        .timestamp = currTimestamp,
        .orderId = nextOrderId++,
        .price = price,
        .quantity = quantity,
        .action = proto::OrderAction::New,
        .side = side,
    };
}

void SyntheticGeneratorStrategy::reset() {
    rng.seed(cfg.seed);
    buyPriceDist.reset();
    sellPriceDist.reset();
    activeOrders.clear();
    generatedCount = 0;
    nextOrderId = 0;
    currTimestamp = 1'000'000'000;
}

bool SyntheticGeneratorStrategy::isExhausted() const noexcept {
    return cfg.maxOrders.has_value() && generatedCount >= *cfg.maxOrders;
}

} // namespace pulse::feed
