/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterReplayStrategy.cpp
 * @brief Implementation of the LobsterReplayStrategy class.
 */

#include <feed/sources/lobster/LobsterReplayStrategy.hpp>

#include <charconv>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace pulse::feed {

namespace {

template <typename T>
bool parseField(std::string_view& line, T& out, bool expectDelimiter) noexcept {
    if (line.empty())
        return false;

    const std::size_t commaPos = line.find(',');
    if (expectDelimiter && commaPos == std::string_view::npos)
        return false;

    const std::string_view token =
        commaPos == std::string_view::npos ? line : line.substr(0, commaPos);
    if (token.empty())
        return false;

    const char* begin = token.data();
    const char* end = begin + token.size();
    const auto [ptr, ec] = std::from_chars(begin, end, out);
    if (ec != std::errc{} || ptr != end)
        return false;

    line = commaPos == std::string_view::npos ? std::string_view{} : line.substr(commaPos + 1);
    return true;
}

std::optional<proto::OrderMessage> parseLobsterLine(std::string_view line) noexcept {
    if (!line.empty() && line.back() == '\r')
        line.remove_suffix(1);
    if (line.empty())
        return std::nullopt;

    double rawTimestamp{};
    if (!parseField(line, rawTimestamp, true) || rawTimestamp < 0.0)
        return std::nullopt;

    std::uint8_t rawAction{};
    if (!parseField(line, rawAction, true))
        return std::nullopt;

    if (rawAction < 1 || rawAction > 3)
        return std::nullopt;

    proto::OrderId orderId{};
    if (!parseField(line, orderId, true))
        return std::nullopt;

    proto::Quantity quantity{};
    if (!parseField(line, quantity, true))
        return std::nullopt;

    proto::Price price{};
    if (!parseField(line, price, true))
        return std::nullopt;

    std::int8_t rawSide{};
    if (!parseField(line, rawSide, false) || (rawSide != -1 && rawSide != 1))
        return std::nullopt;

    return proto::OrderMessage{
        .timestamp = static_cast<proto::Timestamp>(rawTimestamp * 1'000'000'000.0),
        .orderId = orderId,
        .price = price,
        .quantity = quantity,
        .action = static_cast<proto::OrderAction>(rawAction),
        .side = static_cast<proto::Side>(rawSide),
    };
}

} // namespace

LobsterReplayStrategy::LobsterReplayStrategy(const std::filesystem::path& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open())
        throw std::runtime_error("Failed to open LOBSTER file: " + filePath.string());

    std::error_code ec;
    const auto fileSize = std::filesystem::file_size(filePath, ec);
    if (!ec && fileSize > 0)
        orders.reserve(static_cast<std::size_t>(fileSize / 40));

    std::string line;
    while (std::getline(file, line)) {
        if (const auto msg = parseLobsterLine(line))
            orders.push_back(*msg);
    }

    orders.shrink_to_fit();
}

std::optional<proto::OrderMessage> LobsterReplayStrategy::next() {
    if (isExhausted())
        return std::nullopt;
    return orders[currIdx++];
}

void LobsterReplayStrategy::reset() {
    currIdx = 0;
}

bool LobsterReplayStrategy::isExhausted() const noexcept {
    return currIdx >= orders.size();
}

} // namespace pulse::feed
