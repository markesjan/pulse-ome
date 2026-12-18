/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  BinanceAdapterAndStrategyTest.cpp
 * @brief Unit tests for BinanceWsAdapter and BinanceLiveStrategy.
 */

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>

#include <feed/IWebSocketClient.hpp>
#include <feed/sources/binance/BinanceConfig.hpp>
#include <feed/sources/binance/BinanceLiveStrategy.hpp>
#include <feed/sources/binance/BinanceWsAdapter.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed::test {

namespace {

using ::testing::_;
using ::testing::SaveArg;
using ::testing::StrictMock;

class MockWebSocketClient : public IWebSocketClient {
public:
    MOCK_METHOD(void, start, (MessageCallback onMessage, CloseCallback onClose), (override));
    MOCK_METHOD(void, stop, (), (override));
};

} // namespace

TEST(BinanceWsAdapterTest, RejectsZeroScales) {
    BinanceConfig badPrice;
    badPrice.priceScale = 0;
    EXPECT_THROW(BinanceWsAdapter{badPrice}, std::invalid_argument);

    BinanceConfig badQty;
    badQty.qtyScale = 0;
    EXPECT_THROW(BinanceWsAdapter{badQty}, std::invalid_argument);
}

TEST(BinanceWsAdapterTest, AdaptsDepthUpdateBidsAndAsks) {
    BinanceConfig cfg;
    cfg.priceScale = 100;
    cfg.qtyScale = 1'000;
    BinanceWsAdapter adapter{cfg};

    constexpr std::string_view payload = R"({
        "e": "depthUpdate",
        "E": 1700000000123,
        "s": "BTCUSDT",
        "b": [["50000.25", "1.500"]],
        "a": [["50001.00", "2.250"]]
    })";

    const auto msgs = adapter.adapt(payload);
    ASSERT_EQ(msgs.size(), 2U);

    EXPECT_EQ(msgs[0].timestamp, 1'700'000'000'123ULL * 1'000'000ULL);
    EXPECT_EQ(msgs[0].orderId, 0ULL);
    EXPECT_EQ(msgs[0].price, 5'000'025ULL);
    EXPECT_EQ(msgs[0].quantity, 1'500U);
    EXPECT_EQ(msgs[0].action, proto::OrderAction::New);
    EXPECT_EQ(msgs[0].side, proto::Side::Buy);

    EXPECT_EQ(msgs[1].timestamp, 1'700'000'000'123ULL * 1'000'000ULL);
    EXPECT_EQ(msgs[1].orderId, 1ULL);
    EXPECT_EQ(msgs[1].price, 5'000'100ULL);
    EXPECT_EQ(msgs[1].quantity, 2'250U);
    EXPECT_EQ(msgs[1].action, proto::OrderAction::New);
    EXPECT_EQ(msgs[1].side, proto::Side::Sell);
}

TEST(BinanceWsAdapterTest, UpdatingExistingLevelEmitsCancelThenNew) {
    BinanceWsAdapter adapter;

    const auto first = adapter.adapt(R"({
        "e": "depthUpdate",
        "E": 100,
        "b": [["100.00", "1.000"]],
        "a": []
    })");
    ASSERT_EQ(first.size(), 1U);
    EXPECT_EQ(first[0].orderId, 0ULL);

    const auto second = adapter.adapt(R"({
        "e": "depthUpdate",
        "E": 200,
        "b": [["100.00", "2.500"]],
        "a": []
    })");
    ASSERT_EQ(second.size(), 2U);

    EXPECT_EQ(second[0].action, proto::OrderAction::FullCancel);
    EXPECT_EQ(second[0].orderId, 0ULL);
    EXPECT_EQ(second[0].price, 10'000ULL);
    EXPECT_EQ(second[0].quantity, 0U);
    EXPECT_EQ(second[0].side, proto::Side::Buy);

    EXPECT_EQ(second[1].action, proto::OrderAction::New);
    EXPECT_EQ(second[1].orderId, 1ULL);
    EXPECT_EQ(second[1].price, 10'000ULL);
    EXPECT_EQ(second[1].quantity, 2'500U);
    EXPECT_EQ(second[1].side, proto::Side::Buy);
}

TEST(BinanceWsAdapterTest, ZeroQuantityCancelsExistingLevelAndIgnoresUnknownLevel) {
    BinanceWsAdapter adapter;

    ASSERT_EQ(adapter.adapt(R"({"e":"depthUpdate","E":1,"b":[["10.00","1.0"]],"a":[]})").size(),
              1U);

    const auto cancels = adapter.adapt(R"({
        "e": "depthUpdate",
        "E": 2,
        "b": [["10.00", "0.000"], ["20.00", "0.000"]],
        "a": []
    })");
    ASSERT_EQ(cancels.size(), 1U);
    EXPECT_EQ(cancels[0].action, proto::OrderAction::FullCancel);
    EXPECT_EQ(cancels[0].orderId, 0ULL);
    EXPECT_EQ(cancels[0].price, 1'000ULL);
}

TEST(BinanceWsAdapterTest, IgnoresMalformedJsonAndNonDepthEvents) {
    BinanceWsAdapter adapter;

    EXPECT_TRUE(adapter.adapt("not valid json").empty());
    EXPECT_TRUE(adapter.adapt(R"({"e":"trade","E":123})").empty());
    EXPECT_TRUE(adapter.adapt(R"({"e":"depthUpdate","E":-5,"b":[["10.0","1.0"]]})").empty());
}

TEST(BinanceWsAdapterTest, ResetClearsActiveLevelsAndResetsOrderId) {
    BinanceWsAdapter adapter;

    ASSERT_EQ(adapter.adapt(R"({"e":"depthUpdate","E":1,"b":[["10.00","1.0"]],"a":[]})").size(),
              1U);
    adapter.reset();

    const auto afterReset =
        adapter.adapt(R"({"e":"depthUpdate","E":2,"b":[["10.00","2.0"]],"a":[]})");
    ASSERT_EQ(afterReset.size(), 1U);
    EXPECT_EQ(afterReset[0].action, proto::OrderAction::New);
    EXPECT_EQ(afterReset[0].orderId, 0ULL);
}

TEST(BinanceLiveStrategyTest, RejectsNullClient) {
    EXPECT_THROW(BinanceLiveStrategy{nullptr}, std::invalid_argument);
}

TEST(BinanceLiveStrategyTest, StreamsAdaptedMessagesAndDistinguishesNoDataFromExhausted) {
    auto mockClient = std::make_unique<StrictMock<MockWebSocketClient>>();
    IWebSocketClient::MessageCallback msgCb;
    IWebSocketClient::CloseCallback closeCb;

    EXPECT_CALL(*mockClient, start(_, _))
        .WillOnce(testing::DoAll(SaveArg<0>(&msgCb), SaveArg<1>(&closeCb)));
    EXPECT_CALL(*mockClient, stop()).Times(1);

    BinanceLiveStrategy strategy{std::move(mockClient)};
    EXPECT_FALSE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());

    msgCb(R"({"e":"depthUpdate","E":10,"b":[["100.00","1.000"]],"a":[["101.00","2.000"]]})");

    const auto m1 = strategy.next();
    ASSERT_TRUE(m1.has_value());
    EXPECT_EQ(m1->side, proto::Side::Buy);

    closeCb();
    EXPECT_FALSE(strategy.isExhausted());

    const auto m2 = strategy.next();
    ASSERT_TRUE(m2.has_value());
    EXPECT_EQ(m2->side, proto::Side::Sell);

    EXPECT_TRUE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());
}

TEST(BinanceLiveStrategyTest, ResetDrainsBufferedMessagesAndResetsAdapterOnNextMessage) {
    auto mockClient = std::make_unique<StrictMock<MockWebSocketClient>>();
    IWebSocketClient::MessageCallback msgCb;

    EXPECT_CALL(*mockClient, start(_, _)).WillOnce(SaveArg<0>(&msgCb));
    EXPECT_CALL(*mockClient, stop()).Times(1);

    BinanceLiveStrategy strategy{std::move(mockClient)};
    msgCb(R"({"e":"depthUpdate","E":10,"b":[["100.00","1.000"]],"a":[]})");

    strategy.reset();
    EXPECT_FALSE(strategy.next().has_value());

    msgCb(R"({"e":"depthUpdate","E":20,"b":[["100.00","2.000"]],"a":[]})");
    const auto msg = strategy.next();
    ASSERT_TRUE(msg.has_value());
    EXPECT_EQ(msg->action, proto::OrderAction::New);
    EXPECT_EQ(msg->orderId, 0ULL);
}

} // namespace pulse::feed::test
