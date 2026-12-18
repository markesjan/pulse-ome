/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterReplayStrategy.hpp
 * @brief Definition of LOBSTER historical CSV replay ingestion strategy.
 */

#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <vector>

#include <feed/IIngestionStrategy.hpp>
#include <proto/Messages.hpp>

namespace pulse::feed {

class LobsterReplayStrategy final : public IIngestionStrategy {
public:
    explicit LobsterReplayStrategy(const std::filesystem::path& filePath);

    [[nodiscard]] std::optional<proto::OrderMessage> next() override;
    void reset() override;
    bool isExhausted() const noexcept override;

private:
    std::vector<proto::OrderMessage> orders;
    std::size_t currIdx{0};
};

} // namespace pulse::feed
