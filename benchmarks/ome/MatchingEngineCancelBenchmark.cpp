/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  MatchingEngineCancelBenchmark.cpp
 * @brief Benchmarks focused on the order cancellation performance of the MatchingEngine.
 */

#include <benchmark/benchmark.h>
#include <ome/MatchingEngine.hpp>

constexpr int64_t BATCH_SIZE = 10'000;

static void BM_MatchingEngineCancelPartial(benchmark::State& state) {
    const int64_t n = state.range(0);

    auto setupEngine = [n] {
        auto matchingEngine = std::make_unique<pulse::ome::MatchingEngine>(100'000, 20'000);
        std::vector<pulse::proto::TradeEvent> dummyTrades;
        dummyTrades.reserve(static_cast<std::size_t>(n + BATCH_SIZE));

        for (int64_t i = 0; i < n; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(i), 10'000, 100,
                 pulse::ome::EventType::New, pulse::ome::Side::Buy},
                dummyTrades);
        }

        for (int64_t i = 0; i < BATCH_SIZE; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(n + i), 10'000, 100,
                 pulse::ome::EventType::New, pulse::ome::Side::Buy},
                dummyTrades);
        }

        return matchingEngine;
    };

    auto matchingEngine = setupEngine();
    std::vector<pulse::proto::TradeEvent> trades;
    trades.reserve(BATCH_SIZE);
    int64_t cancelId = n;

    while (state.KeepRunningBatch(BATCH_SIZE)) {
        for (int64_t i = 0; i < BATCH_SIZE; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(cancelId++), 10'000, 10,
                 pulse::ome::EventType::PartialCancel, pulse::ome::Side::Buy},
                trades);
        }

        state.PauseTiming();
        matchingEngine = setupEngine();
        trades.clear();
        cancelId = n;
        state.ResumeTiming();
    }

    state.SetComplexityN(n);
    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(BM_MatchingEngineCancelPartial)
    ->RangeMultiplier(4)
    ->Range(8, 50'000)
    ->Complexity(benchmark::oAuto)
    ->Unit(benchmark::kNanosecond);

static void BM_MatchingEngineCancelFull(benchmark::State& state) {
    const int64_t n = state.range(0);

    auto setupEngine = [n] {
        auto matchingEngine = std::make_unique<pulse::ome::MatchingEngine>(100'000, 20'000);
        std::vector<pulse::proto::TradeEvent> dummyTrades;
        dummyTrades.reserve(static_cast<std::size_t>(n + BATCH_SIZE));

        for (int64_t i = 0; i < n; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(i), 10'000, 100,
                 pulse::ome::EventType::New, pulse::ome::Side::Buy},
                dummyTrades);
        }

        for (int64_t i = 0; i < BATCH_SIZE; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(n + i), 10'000, 100,
                 pulse::ome::EventType::New, pulse::ome::Side::Buy},
                dummyTrades);
        }

        return matchingEngine;
    };

    auto matchingEngine = setupEngine();
    std::vector<pulse::proto::TradeEvent> trades;
    trades.reserve(BATCH_SIZE);
    int64_t cancelId = n;

    while (state.KeepRunningBatch(BATCH_SIZE)) {
        for (int64_t i = 0; i < BATCH_SIZE; ++i) {
            matchingEngine->processOrder(
                {1'000'000'000, static_cast<pulse::ome::OrderId>(cancelId++), 10'000, 100,
                 pulse::ome::EventType::FullCancel, pulse::ome::Side::Buy},
                trades);
        }

        state.PauseTiming();
        matchingEngine = setupEngine();
        trades.clear();
        cancelId = n;
        state.ResumeTiming();
    }

    state.SetComplexityN(n);
    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(BM_MatchingEngineCancelFull)
    ->RangeMultiplier(4)
    ->Range(8, 50'000)
    ->Complexity(benchmark::oAuto)
    ->Unit(benchmark::kNanosecond);
