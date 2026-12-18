/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterReplayStrategyTest.cpp
 * @brief Unit tests for LobsterReplayStrategy.
 */

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

#include <feed/sources/lobster/LobsterReplayStrategy.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed::test {

class LobsterReplayStrategyTest : public testing::Test {
protected:
    std::filesystem::path tempFile;

    void SetUp() override {
        const auto* info = testing::UnitTest::GetInstance()->current_test_info();
        tempFile = std::filesystem::temp_directory_path() /
                   ("pulse_lobster_test_" + std::string{info->name()} + ".csv");
        std::filesystem::remove(tempFile);
    }

    void TearDown() override { std::filesystem::remove(tempFile); }

    void writeCsv(std::string_view content) const {
        std::ofstream out(tempFile, std::ios::binary);
        out << content;
    }
};

TEST_F(LobsterReplayStrategyTest, LoadsValidCsvPreservingRawExternalOrderIds) {
    writeCsv(
        "34200.003988397,1,16135101,300,309500,1\n"
        "34200.012345678,4,16135102,100,309500,1\n"
        "34200.020000000,5,16135103,50,309500,-1\n"
        "34200.100000000,2,16135101,100,309500,1\n"
        "34200.203283207,3,16166153,100,309700,-1\n");

    LobsterReplayStrategy strategy{tempFile};
    EXPECT_FALSE(strategy.isExhausted());

    const auto m1 = strategy.next();
    ASSERT_TRUE(m1.has_value());
    EXPECT_EQ(m1->timestamp, 34'200'003'988'397ULL);
    EXPECT_EQ(m1->action, proto::OrderAction::New);
    EXPECT_EQ(m1->orderId, 16'135'101ULL);
    EXPECT_EQ(m1->quantity, 300U);
    EXPECT_EQ(m1->price, 309'500ULL);
    EXPECT_EQ(m1->side, proto::Side::Buy);

    const auto m2 = strategy.next();
    ASSERT_TRUE(m2.has_value());
    EXPECT_EQ(m2->action, proto::OrderAction::PartialCancel);
    EXPECT_EQ(m2->orderId, 16'135'101ULL);
    EXPECT_EQ(m2->quantity, 100U);
    EXPECT_EQ(m2->side, proto::Side::Buy);

    const auto m3 = strategy.next();
    ASSERT_TRUE(m3.has_value());
    EXPECT_EQ(m3->timestamp, 34'200'203'283'207ULL);
    EXPECT_EQ(m3->action, proto::OrderAction::FullCancel);
    EXPECT_EQ(m3->orderId, 16'166'153ULL);
    EXPECT_EQ(m3->quantity, 100U);
    EXPECT_EQ(m3->price, 309'700ULL);
    EXPECT_EQ(m3->side, proto::Side::Sell);

    EXPECT_TRUE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());
}

TEST_F(LobsterReplayStrategyTest, HandlesCrlfAndSkipsMalformedAndEmptyLines) {
    writeCsv(
        "\r\n"
        "34200.03988397,1,16135101,300,309500,1\r\n"
        "-1.0,1,16135101,300,309500,1\r\n"
        "some,random,words\r\n"
        "missing_commas\r\n"
        "34200.05,1,16135101,300,309500,99\r\n"
        "34200.203283207,3,16166153,100,309700,-1\r\n");

    LobsterReplayStrategy strategy{tempFile};

    const auto m1 = strategy.next();
    ASSERT_TRUE(m1.has_value());
    EXPECT_EQ(m1->orderId, 16'135'101ULL);

    const auto m2 = strategy.next();
    ASSERT_TRUE(m2.has_value());
    EXPECT_EQ(m2->orderId, 16'166'153ULL);

    EXPECT_TRUE(strategy.isExhausted());
}

TEST_F(LobsterReplayStrategyTest, EmptyFileIsImmediatelyExhausted) {
    writeCsv("");

    LobsterReplayStrategy strategy{tempFile};
    EXPECT_TRUE(strategy.isExhausted());
    EXPECT_FALSE(strategy.next().has_value());
}

TEST_F(LobsterReplayStrategyTest, ResetReplaysFromBeginning) {
    writeCsv(
        "1.0,1,10,50,1000,1\n"
        "2.0,3,10,50,1000,1\n");

    LobsterReplayStrategy strategy{tempFile};
    ASSERT_TRUE(strategy.next().has_value());
    ASSERT_TRUE(strategy.next().has_value());
    EXPECT_TRUE(strategy.isExhausted());

    strategy.reset();
    EXPECT_FALSE(strategy.isExhausted());

    const auto m1 = strategy.next();
    ASSERT_TRUE(m1.has_value());
    EXPECT_EQ(m1->orderId, 10ULL);
    EXPECT_EQ(m1->action, proto::OrderAction::New);
}

TEST_F(LobsterReplayStrategyTest, ThrowsOnMissingFile) {
    const auto missing = std::filesystem::temp_directory_path() / "nonexistent_lobster_xyz_123.csv";
    EXPECT_THROW(LobsterReplayStrategy{missing}, std::runtime_error);
}

} // namespace pulse::feed::test
