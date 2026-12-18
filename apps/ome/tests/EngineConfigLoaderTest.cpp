/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  EngineConfigLoaderTest.cpp
 * @brief Unit tests for the EngineConfigLoader class.
 */

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#include <ome/EngineConfig.hpp>
#include <ome/EngineConfigLoader.hpp>

namespace pulse::ome {

TEST(EngineConfigLoaderTest, ParsesEmptyObjectAsDefaults) {
    const EngineConfig cfg = EngineConfigLoader::parse("{}");

    EXPECT_EQ(cfg.maxOrders, 10'000'000U);
    EXPECT_EQ(cfg.maxPrice, 100'000'000ULL);
    EXPECT_EQ(cfg.bookDepth, 10U);
    EXPECT_EQ(cfg.statusInterval, std::chrono::milliseconds{100});
    EXPECT_EQ(cfg.cpuCore, -1);
    EXPECT_FALSE(cfg.lockMemory);
    EXPECT_TRUE(cfg.publishLatency);
}

TEST(EngineConfigLoaderTest, ParsesAllFields) {
    const EngineConfig cfg = EngineConfigLoader::parse(R"({
        "maxOrders": 500000,
        "maxPrice": 200000,
        "bookDepth": 25,
        "statusIntervalMs": 250,
        "cpuCore": 3,
        "lockMemory": true,
        "publishLatency": false
    })");

    EXPECT_EQ(cfg.maxOrders, 500'000U);
    EXPECT_EQ(cfg.maxPrice, 200'000ULL);
    EXPECT_EQ(cfg.bookDepth, 25U);
    EXPECT_EQ(cfg.statusInterval, std::chrono::milliseconds{250});
    EXPECT_EQ(cfg.cpuCore, 3);
    EXPECT_TRUE(cfg.lockMemory);
    EXPECT_FALSE(cfg.publishLatency);
}

TEST(EngineConfigLoaderTest, RejectsInvalidJsonAndInvalidFieldTypesOrRanges) {
    EXPECT_THROW((void)EngineConfigLoader::parse("not json"), std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse("[]"), std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"maxOrders": 0})"), std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"maxPrice": 0})"), std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"cpuCore": -2})"), std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"statusIntervalMs": -1})"),
                 std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"lockMemory": "true"})"),
                 std::invalid_argument);
    EXPECT_THROW((void)EngineConfigLoader::parse(R"({"publishLatency": 1})"),
                 std::invalid_argument);
}

TEST(EngineConfigLoaderTest, LoadFromFileLoadsValidConfigAndThrowsOnMissingFile) {
    const auto tempFile =
        std::filesystem::temp_directory_path() / "pulse_ome_config_loader_test.json";
    {
        std::ofstream out(tempFile);
        out << R"({"maxOrders": 1234, "cpuCore": 2, "lockMemory": true})";
    }

    const EngineConfig cfg = EngineConfigLoader::loadFromFile(tempFile);
    std::filesystem::remove(tempFile);

    EXPECT_EQ(cfg.maxOrders, 1'234U);
    EXPECT_EQ(cfg.cpuCore, 2);
    EXPECT_TRUE(cfg.lockMemory);

    EXPECT_THROW((void)EngineConfigLoader::loadFromFile(std::filesystem::temp_directory_path() /
                                                        "nonexistent_ome_cfg_123.json"),
                 std::runtime_error);
}

} // namespace pulse::ome
