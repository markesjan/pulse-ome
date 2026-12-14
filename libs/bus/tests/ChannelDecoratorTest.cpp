/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

#include <bus/ChannelDecorator.hpp>
#include <bus/ITransportChannel.hpp>
#include <bus/LatencyChannelDecorator.hpp>
#include <bus/TimeoutChannelDecorator.hpp>
#include <bus/inproc/InProcessTransportChannel.hpp>
#include <proto/Types.hpp>

namespace pulse::bus::test {

namespace {

using ::testing::DoAll;
using ::testing::Return;
using ::testing::SetArgReferee;
using ::testing::StrictMock;

template <proto::Transportable T>
class MockTransportChannel : public ITransportChannel<T> {
public:
    MOCK_METHOD(bool, tryPush, (const T& item), (noexcept, override));
    MOCK_METHOD(bool, push, (const T& item), (noexcept, override));
    MOCK_METHOD(bool, tryPop, (T & item), (noexcept, override));
    MOCK_METHOD(bool, pop, (T & item), (noexcept, override));
    MOCK_METHOD(void, close, (), (noexcept, override));
    MOCK_METHOD(bool, isClosed, (), (const, noexcept, override));
    MOCK_METHOD(std::size_t, size, (), (const, noexcept, override));
    MOCK_METHOD(std::size_t, capacity, (), (const, noexcept, override));
    MOCK_METHOD(bool, empty, (), (const, noexcept, override));
};

template <proto::Transportable T>
class PassThroughDecorator final : public ChannelDecorator<T> {
public:
    explicit PassThroughDecorator(std::unique_ptr<ITransportChannel<T>> channel)
        : ChannelDecorator<T>(std::move(channel)) {}
};

} // namespace

TEST(ChannelDecoratorTest, RejectsNullChannel) {
    EXPECT_THROW((PassThroughDecorator<int>(nullptr)), std::invalid_argument);
}

TEST(ChannelDecoratorTest, ForwardsAllOperationsToWrappedChannel) {
    auto mock = std::make_unique<StrictMock<MockTransportChannel<int>>>();
    auto* mockPtr = mock.get();

    EXPECT_CALL(*mockPtr, tryPush(10)).WillOnce(Return(true));
    EXPECT_CALL(*mockPtr, push(20)).WillOnce(Return(false));
    EXPECT_CALL(*mockPtr, tryPop(testing::_)).WillOnce(DoAll(SetArgReferee<0>(10), Return(true)));
    EXPECT_CALL(*mockPtr, pop(testing::_)).WillOnce(DoAll(SetArgReferee<0>(20), Return(true)));
    EXPECT_CALL(*mockPtr, size()).WillOnce(Return(3U));
    EXPECT_CALL(*mockPtr, capacity()).WillOnce(Return(64U));
    EXPECT_CALL(*mockPtr, empty()).WillOnce(Return(false));
    EXPECT_CALL(*mockPtr, close()).Times(1);
    EXPECT_CALL(*mockPtr, isClosed()).WillOnce(Return(true));

    PassThroughDecorator<int> decorator(std::move(mock));

    EXPECT_TRUE(decorator.tryPush(10));
    EXPECT_FALSE(decorator.push(20));

    int popped = 0;
    EXPECT_TRUE(decorator.tryPop(popped));
    EXPECT_EQ(popped, 10);

    EXPECT_TRUE(decorator.pop(popped));
    EXPECT_EQ(popped, 20);

    EXPECT_EQ(decorator.size(), 3U);
    EXPECT_EQ(decorator.capacity(), 64U);
    EXPECT_FALSE(decorator.empty());

    decorator.close();
    EXPECT_TRUE(decorator.isClosed());
}

TEST(LatencyChannelDecoratorTest, RejectsNullChannel) {
    EXPECT_THROW((LatencyChannelDecorator<int>(nullptr)), std::invalid_argument);
}

TEST(LatencyChannelDecoratorTest, InitialStatsAreZero) {
    auto channel = std::make_unique<InProcessTransportChannel<int, 8>>();
    LatencyChannelDecorator<int> decorator(std::move(channel));

    const auto pushStats = decorator.pushStats();
    EXPECT_EQ(pushStats.count, 0U);
    EXPECT_EQ(pushStats.totalCycles, 0U);
    EXPECT_EQ(pushStats.minCycles, 0U);
    EXPECT_EQ(pushStats.maxCycles, 0U);
    EXPECT_EQ(pushStats.lastCycles, 0U);
    EXPECT_DOUBLE_EQ(pushStats.avgCycles(), 0.0);
    EXPECT_EQ(pushStats.avgNs(), 0U);
    EXPECT_EQ(pushStats.minNs(), 0U);
    EXPECT_EQ(pushStats.maxNs(), 0U);
    EXPECT_EQ(pushStats.lastNs(), 0U);

    const auto popStats = decorator.popStats();
    EXPECT_EQ(popStats.count, 0U);
    EXPECT_EQ(popStats.totalCycles, 0U);
    EXPECT_DOUBLE_EQ(popStats.avgCycles(), 0.0);
}

TEST(LatencyChannelDecoratorTest, RecordsSuccessfulPushAndPopLatencies) {
    auto channel = std::make_unique<InProcessTransportChannel<int, 8>>();
    LatencyChannelDecorator<int> decorator(std::move(channel));

    ASSERT_TRUE(decorator.tryPush(1));
    ASSERT_TRUE(decorator.push(2));
    ASSERT_TRUE(decorator.tryPush(3));

    int out = 0;
    ASSERT_TRUE(decorator.tryPop(out));
    EXPECT_EQ(out, 1);
    ASSERT_TRUE(decorator.pop(out));
    EXPECT_EQ(out, 2);

    const auto pushStats = decorator.pushStats();
    EXPECT_EQ(pushStats.count, 3U);
    EXPECT_LE(pushStats.minCycles, pushStats.avgCycles());
    EXPECT_LE(pushStats.avgCycles(), static_cast<double>(pushStats.maxCycles));
    EXPECT_GE(pushStats.totalCycles, pushStats.minCycles);
    EXPECT_GE(pushStats.lastCycles, pushStats.minCycles);
    EXPECT_LE(pushStats.lastCycles, pushStats.maxCycles);
    EXPECT_LE(pushStats.minNs(), pushStats.maxNs());
    EXPECT_LE(pushStats.avgNs(), pushStats.maxNs());
    EXPECT_LE(pushStats.lastNs(), pushStats.maxNs());

    const auto popStats = decorator.popStats();
    EXPECT_EQ(popStats.count, 2U);
    EXPECT_LE(popStats.minCycles, popStats.avgCycles());
    EXPECT_LE(popStats.avgCycles(), static_cast<double>(popStats.maxCycles));

    decorator.resetStats();
    EXPECT_EQ(decorator.pushStats().count, 0U);
    EXPECT_EQ(decorator.popStats().count, 0U);
    EXPECT_EQ(decorator.pushStats().minCycles, 0U);
    EXPECT_EQ(decorator.popStats().maxCycles, 0U);
}

TEST(LatencyChannelDecoratorTest, FailedOperationsDoNotPolluteStats) {
    auto mock = std::make_unique<StrictMock<MockTransportChannel<int>>>();
    auto* mockPtr = mock.get();

    EXPECT_CALL(*mockPtr, tryPush(1)).WillOnce(Return(false));
    EXPECT_CALL(*mockPtr, push(2)).WillOnce(Return(false));
    EXPECT_CALL(*mockPtr, tryPop(testing::_)).WillOnce(Return(false));
    EXPECT_CALL(*mockPtr, pop(testing::_)).WillOnce(Return(false));

    LatencyChannelDecorator<int> decorator(std::move(mock));

    int out = 0;
    EXPECT_FALSE(decorator.tryPush(1));
    EXPECT_FALSE(decorator.push(2));
    EXPECT_FALSE(decorator.tryPop(out));
    EXPECT_FALSE(decorator.pop(out));

    EXPECT_EQ(decorator.pushStats().count, 0U);
    EXPECT_EQ(decorator.popStats().count, 0U);
}

TEST(LatencyChannelDecoratorTest, MultiThreadedSpscStressRecordsExactCounts) {
    constexpr std::size_t CAPACITY = 256;
    constexpr std::uint64_t TOTAL_MESSAGES = 100'000ULL;

    LatencyChannelDecorator<std::uint64_t> decorator(
        std::make_unique<InProcessTransportChannel<std::uint64_t, CAPACITY>>());

    std::jthread producer([&]() {
        for (std::uint64_t i = 0; i < TOTAL_MESSAGES; ++i) {
            ASSERT_TRUE(decorator.push(i));
        }
        decorator.close();
    });

    std::uint64_t expected = 0;
    std::jthread consumer([&]() {
        std::uint64_t value = 0;
        while (decorator.pop(value)) {
            EXPECT_EQ(value, expected);
            ++expected;
        }
    });

    producer.join();
    consumer.join();

    EXPECT_EQ(expected, TOTAL_MESSAGES);
    EXPECT_EQ(decorator.pushStats().count, TOTAL_MESSAGES);
    EXPECT_EQ(decorator.popStats().count, TOTAL_MESSAGES);
}

TEST(TimeoutChannelDecoratorTest, RejectsNullChannelAndNegativeTimeouts) {
    EXPECT_THROW((TimeoutChannelDecorator<int>(nullptr, std::chrono::milliseconds(1))),
                 std::invalid_argument);

    EXPECT_THROW(
        (TimeoutChannelDecorator<int>(std::make_unique<InProcessTransportChannel<int, 4>>(),
                                      std::chrono::nanoseconds(-1), std::chrono::nanoseconds(0))),
        std::invalid_argument);

    EXPECT_THROW(
        (TimeoutChannelDecorator<int>(std::make_unique<InProcessTransportChannel<int, 4>>(),
                                      std::chrono::nanoseconds(0), std::chrono::nanoseconds(-1))),
        std::invalid_argument);
}

TEST(TimeoutChannelDecoratorTest, FastPathSucceedsWithoutTimeouts) {
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 4>>(),
                                           std::chrono::milliseconds(10),
                                           std::chrono::milliseconds(20));

    ASSERT_TRUE(decorator.push(42));
    int value = 0;
    ASSERT_TRUE(decorator.pop(value));
    EXPECT_EQ(value, 42);

    EXPECT_EQ(decorator.pushTimeoutCount(), 0U);
    EXPECT_EQ(decorator.popTimeoutCount(), 0U);
}

TEST(TimeoutChannelDecoratorTest, PushTimesOutWhenChannelRemainsFull) {
    constexpr auto PUSH_TIMEOUT = std::chrono::milliseconds(5);
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 2>>(),
                                           PUSH_TIMEOUT);

    ASSERT_TRUE(decorator.tryPush(1));
    ASSERT_TRUE(decorator.tryPush(2));

    const auto start = std::chrono::steady_clock::now();
    const bool pushed = decorator.push(3);
    const auto elapsed = std::chrono::steady_clock::now() - start;

    EXPECT_FALSE(pushed);
    EXPECT_EQ(decorator.pushTimeoutCount(), 1U);
    EXPECT_EQ(decorator.popTimeoutCount(), 0U);
    EXPECT_GE(elapsed, PUSH_TIMEOUT);
}

TEST(TimeoutChannelDecoratorTest, PopTimesOutWhenChannelRemainsEmpty) {
    constexpr auto POP_TIMEOUT = std::chrono::milliseconds(5);
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 2>>(),
                                           POP_TIMEOUT);

    int value = 777;
    const auto start = std::chrono::steady_clock::now();
    const bool popped = decorator.pop(value);
    const auto elapsed = std::chrono::steady_clock::now() - start;

    EXPECT_FALSE(popped);
    EXPECT_EQ(value, 777);
    EXPECT_EQ(decorator.popTimeoutCount(), 1U);
    EXPECT_EQ(decorator.pushTimeoutCount(), 0U);
    EXPECT_GE(elapsed, POP_TIMEOUT);
}

TEST(TimeoutChannelDecoratorTest, ZeroTimeoutFailsImmediatelyWithoutBlocking) {
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 2>>(),
                                           std::chrono::nanoseconds(0));

    int value = 0;
    EXPECT_FALSE(decorator.pop(value));
    EXPECT_EQ(decorator.popTimeoutCount(), 1U);

    ASSERT_TRUE(decorator.push(10));
    ASSERT_TRUE(decorator.push(20));
    EXPECT_FALSE(decorator.push(30));
    EXPECT_EQ(decorator.pushTimeoutCount(), 1U);

    decorator.resetTimeoutCounts();
    EXPECT_EQ(decorator.pushTimeoutCount(), 0U);
    EXPECT_EQ(decorator.popTimeoutCount(), 0U);
}

TEST(TimeoutChannelDecoratorTest, PushAndPopSucceedWhenUnblockedBeforeDeadline) {
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 2>>(),
                                           std::chrono::milliseconds(200));

    ASSERT_TRUE(decorator.tryPush(1));
    ASSERT_TRUE(decorator.tryPush(2));

    std::atomic<bool> pushBlocked{false};
    bool pushResult = false;

    std::jthread producer([&]() {
        pushBlocked.store(true, std::memory_order::release);
        pushResult = decorator.push(3);
    });

    while (!pushBlocked.load(std::memory_order::acquire)) {
        std::this_thread::yield();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));

    int first = 0;
    ASSERT_TRUE(decorator.pop(first));
    EXPECT_EQ(first, 1);

    producer.join();
    EXPECT_TRUE(pushResult);
    EXPECT_EQ(decorator.pushTimeoutCount(), 0U);

    int second = 0;
    int third = 0;
    ASSERT_TRUE(decorator.pop(second));
    ASSERT_TRUE(decorator.pop(third));
    EXPECT_EQ(second, 2);
    EXPECT_EQ(third, 3);
}

TEST(TimeoutChannelDecoratorTest, CloseUnblocksWithoutCountingAsTimeoutAndDrainsRemaining) {
    TimeoutChannelDecorator<int> decorator(std::make_unique<InProcessTransportChannel<int, 2>>(),
                                           std::chrono::milliseconds(500));

    ASSERT_TRUE(decorator.tryPush(1));
    ASSERT_TRUE(decorator.tryPush(2));

    std::atomic<bool> producerStarted{false};
    bool pushResult = true;

    std::jthread producer([&]() {
        producerStarted.store(true, std::memory_order::release);
        pushResult = decorator.push(3);
    });

    while (!producerStarted.load(std::memory_order::acquire)) {
        std::this_thread::yield();
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));

    decorator.close();
    producer.join();

    EXPECT_FALSE(pushResult);
    EXPECT_EQ(decorator.pushTimeoutCount(), 0U);

    int value = 0;
    EXPECT_TRUE(decorator.pop(value));
    EXPECT_EQ(value, 1);
    EXPECT_TRUE(decorator.pop(value));
    EXPECT_EQ(value, 2);
    EXPECT_FALSE(decorator.pop(value));
    EXPECT_EQ(decorator.popTimeoutCount(), 0U);
}

TEST(ChannelDecoratorCompositionTest, LatencyWrappingTimeoutOverInProcessChannel) {
    auto inner = std::make_unique<InProcessTransportChannel<int, 2>>();
    auto timeoutChannel = std::make_unique<TimeoutChannelDecorator<int>>(
        std::move(inner), std::chrono::milliseconds(3));
    auto* timeoutPtr = timeoutChannel.get();

    LatencyChannelDecorator<int> composed(std::move(timeoutChannel));

    ASSERT_TRUE(composed.push(100));
    ASSERT_TRUE(composed.push(200));
    EXPECT_FALSE(composed.push(300));

    EXPECT_EQ(timeoutPtr->pushTimeoutCount(), 1U);
    EXPECT_EQ(composed.pushStats().count, 2U);

    int value = 0;
    ASSERT_TRUE(composed.pop(value));
    EXPECT_EQ(value, 100);
    ASSERT_TRUE(composed.pop(value));
    EXPECT_EQ(value, 200);
    EXPECT_FALSE(composed.pop(value));

    EXPECT_EQ(timeoutPtr->popTimeoutCount(), 1U);
    EXPECT_EQ(composed.popStats().count, 2U);
}

} // namespace pulse::bus::test
