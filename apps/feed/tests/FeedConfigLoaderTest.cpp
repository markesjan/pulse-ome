/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedConfigLoaderTest.cpp
 * @brief Unit tests for FeedConfigLoader and source-specific config loaders.
 */

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#include <feed/FeedConfig.hpp>
#include <feed/FeedConfigLoader.hpp>
#include <feed/IIngestionStrategy.hpp>
#include <feed/ISourceConfig.hpp>
#include <feed/ISourceConfigLoader.hpp>
#include <feed/sources/binance/BinanceConfig.hpp>
#include <feed/sources/lobster/LobsterConfig.hpp>
#include <feed/sources/synthetic/SyntheticConfig.hpp>

namespace pulse::feed::test {

namespace {

class CustomDummyStrategy final : public IIngestionStrategy {
public:
    std::optional<proto::OrderMessage> next() override { return std::nullopt; }

    void reset() override {}

    bool isExhausted() const noexcept override { return true; }
};

class CustomSourceConfig final : public ISourceConfig {
public:
    std::string tag;

    explicit CustomSourceConfig(std::string value) : tag{std::move(value)} {}

    UPtrIngestStrategy createStrategy() const override {
        return std::make_unique<CustomDummyStrategy>();
    }
};

class CustomSourceConfigLoader final : public ISourceConfigLoader {
public:
    std::string_view sourceName() const noexcept override { return "custom"; }

    UPtrSourceConfig load(const nlohmann::json& json) const override {
        return std::make_unique<CustomSourceConfig>(json.value("tag", "default"));
    }
};

} // namespace

TEST(FeedConfigLoaderTest, ParsesEmptyObjectAsDefaultSynthetic) {
    const FeedConfigLoader loader;
    const FeedConfig cfg = loader.parse("{}");

    EXPECT_FALSE(cfg.autoPlay);
    EXPECT_DOUBLE_EQ(cfg.speed, 0.0);
    EXPECT_FALSE(cfg.lockMemory);
    ASSERT_NE(cfg.source, nullptr);

    const auto* syn = dynamic_cast<const SyntheticConfig*>(cfg.source.get());
    ASSERT_NE(syn, nullptr);
    EXPECT_EQ(syn->seed, 42U);
    EXPECT_FALSE(syn->maxOrders.has_value());

    const auto strategy = cfg.source->createStrategy();
    EXPECT_NE(strategy, nullptr);
}

TEST(FeedConfigLoaderTest, ParsesSyntheticConfigFieldsAndNullMaxOrders) {
    const FeedConfigLoader loader;
    const FeedConfig cfg = loader.parse(R"({
        "source": "synthetic",
        "autoPlay": true,
        "speed": 2.5,
        "lockMemory": true,
        "synthetic": {
            "seed": 99,
            "maxOrders": 500,
            "cancelPercent": 20,
            "basePrice": 25000,
            "meanOffset": 10.5,
            "stdDev": 4.5
        }
    })");

    EXPECT_TRUE(cfg.autoPlay);
    EXPECT_DOUBLE_EQ(cfg.speed, 2.5);
    EXPECT_TRUE(cfg.lockMemory);

    const auto* syn = dynamic_cast<const SyntheticConfig*>(cfg.source.get());
    ASSERT_NE(syn, nullptr);
    EXPECT_EQ(syn->seed, 99U);
    ASSERT_TRUE(syn->maxOrders.has_value());
    EXPECT_EQ(*syn->maxOrders, 500U);
    EXPECT_EQ(syn->cancelPercent, 20U);
    EXPECT_EQ(syn->basePrice, 25'000ULL);
    EXPECT_DOUBLE_EQ(syn->meanOffset, 10.5);
    EXPECT_DOUBLE_EQ(syn->stdDev, 4.5);

    const FeedConfig unbounded = loader.parse(R"({
        "source": "synthetic",
        "synthetic": { "maxOrders": null }
    })");
    const auto* synUnbounded = dynamic_cast<const SyntheticConfig*>(unbounded.source.get());
    ASSERT_NE(synUnbounded, nullptr);
    EXPECT_FALSE(synUnbounded->maxOrders.has_value());
}

TEST(FeedConfigLoaderTest, ParsesLobsterConfigAndRejectsMissingInputFile) {
    const FeedConfigLoader loader;
    const FeedConfig cfg = loader.parse(R"({
        "source": "lobster",
        "lobster": {
            "inputFile": "data/LOBSTER/MSFT/MSFT_2012-06-21_message_lvl10.csv"
        }
    })");

    const auto* lob = dynamic_cast<const LobsterConfig*>(cfg.source.get());
    ASSERT_NE(lob, nullptr);
    EXPECT_EQ(lob->inputFile, "data/LOBSTER/MSFT/MSFT_2012-06-21_message_lvl10.csv");

    EXPECT_THROW((void)loader.parse(R"({"source":"lobster","lobster":{}})"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"source":"lobster","lobster":{"inputFile":""}})"),
                 std::invalid_argument);
}

TEST(FeedConfigLoaderTest, ParsesBinanceConfigCustomAndDefaultUrl) {
    const FeedConfigLoader loader;

    const FeedConfig defCfg = loader.parse(R"({"source": "binance"})");
    const auto* defBin = dynamic_cast<const BinanceConfig*>(defCfg.source.get());
    ASSERT_NE(defBin, nullptr);
    EXPECT_EQ(defBin->url, "wss://stream.binance.com:9443/ws/btcusdt@depth@100ms");
    EXPECT_EQ(defBin->priceScale, 100ULL);
    EXPECT_EQ(defBin->qtyScale, 1'000ULL);

    const FeedConfig customCfg = loader.parse(R"({
        "source": "binance",
        "binance": {
            "url": "wss://stream.binance.com:443/ws/ethusdt@depth@100ms",
            "priceScale": 1000,
            "qtyScale": 10000
        }
    })");
    const auto* customBin = dynamic_cast<const BinanceConfig*>(customCfg.source.get());
    ASSERT_NE(customBin, nullptr);
    EXPECT_EQ(customBin->url, "wss://stream.binance.com:443/ws/ethusdt@depth@100ms");
    EXPECT_EQ(customBin->priceScale, 1'000ULL);
    EXPECT_EQ(customBin->qtyScale, 10'000ULL);
}

TEST(FeedConfigLoaderTest, RejectsInvalidJsonUnsupportedSourceAndInvalidCommonFields) {
    const FeedConfigLoader loader;

    EXPECT_THROW((void)loader.parse("not json"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse("[]"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"source": "unknown"})"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"autoPlay": "yes"})"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"speed": -1.0})"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"lockMemory": 1})"), std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"synthetic": {"cancelPercent": 150}})"),
                 std::invalid_argument);
    EXPECT_THROW((void)loader.parse(R"({"source": "binance", "binance": {"url": ""}})"),
                 std::invalid_argument);
}

TEST(FeedConfigLoaderTest, RegisterLoaderSupportsCustomSource) {
    FeedConfigLoader loader;
    loader.registerLoader(std::make_unique<CustomSourceConfigLoader>());

    const FeedConfig cfg = loader.parse(R"({
        "source": "custom",
        "custom": { "tag": "iex" }
    })");

    const auto* custom = dynamic_cast<const CustomSourceConfig*>(cfg.source.get());
    ASSERT_NE(custom, nullptr);
    EXPECT_EQ(custom->tag, "iex");
    EXPECT_TRUE(cfg.source->createStrategy()->isExhausted());
}

TEST(FeedConfigLoaderTest, LoadFromFileLoadsValidConfigAndThrowsOnMissingFile) {
    const auto tempFile =
        std::filesystem::temp_directory_path() / "pulse_feed_config_loader_test.json";
    {
        std::ofstream out(tempFile);
        out << R"({"source":"synthetic","autoPlay":true,"synthetic":{"seed":7}})";
    }

    const FeedConfigLoader loader;
    const FeedConfig cfg = loader.loadFromFile(tempFile);
    std::filesystem::remove(tempFile);

    EXPECT_TRUE(cfg.autoPlay);
    const auto* syn = dynamic_cast<const SyntheticConfig*>(cfg.source.get());
    ASSERT_NE(syn, nullptr);
    EXPECT_EQ(syn->seed, 7U);

    EXPECT_THROW((void)loader.loadFromFile(std::filesystem::temp_directory_path() /
                                           "nonexistent_feed_cfg_123.json"),
                 std::runtime_error);
}

} // namespace pulse::feed::test
