/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticGeneratorStrategy.hpp
 * @brief Definition of synthetic order stream ingestion strategy.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <random>

#include <feed/IIngestionStrategy.hpp>
#include <feed/sources/synthetic/SyntheticConfig.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed {

class SyntheticGeneratorStrategy final : public IIngestionStrategy {
public:
    SyntheticGeneratorStrategy();
    explicit SyntheticGeneratorStrategy(SyntheticConfig config);

    [[nodiscard]] std::optional<proto::OrderMessage> next() override;
    void reset() override;
    bool isExhausted() const noexcept override;

private:
    struct ActiveOrder {
        proto::OrderId id;
        proto::Side side;
    };

    SyntheticConfig cfg;
    std::mt19937 rng;
    std::uniform_int_distribution<int> eventDist{1, 100};
    std::uniform_int_distribution<int> sideDist{0, 1};
    std::uniform_int_distribution<proto::Quantity> quantityDist{1, 100};
    std::uniform_int_distribution<int> cancelTypeDist{2, 3};
    std::uniform_int_distribution<proto::Quantity> partialQtyDist{1, 10};
    std::normal_distribution<double> buyPriceDist;
    std::normal_distribution<double> sellPriceDist;

    static constexpr std::size_t MAX_ACTIVE_ORDERS = 100;

    std::deque<ActiveOrder> activeOrders;
    std::size_t generatedCount{0};
    proto::OrderId nextOrderId{0};
    proto::Timestamp currTimestamp{1'000'000'000};
};

} // namespace pulse::feed
