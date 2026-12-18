/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IIngestionStrategy.hpp
 * @brief Definition of the abstract market data ingestion strategy interface.
 */

#pragma once

#include <memory>
#include <optional>

#include <proto/Messages.hpp>

namespace pulse::feed {

class IIngestionStrategy {
public:
    virtual ~IIngestionStrategy() = default;

    IIngestionStrategy(const IIngestionStrategy&) = delete;
    IIngestionStrategy& operator=(const IIngestionStrategy&) = delete;
    IIngestionStrategy(IIngestionStrategy&&) = delete;
    IIngestionStrategy& operator=(IIngestionStrategy&&) = delete;

    [[nodiscard]] virtual std::optional<proto::OrderMessage> next() = 0;
    virtual void reset() = 0;
    virtual bool isExhausted() const noexcept = 0;

protected:
    IIngestionStrategy() = default;
};

using UPtrIngestStrategy = std::unique_ptr<IIngestionStrategy>;

} // namespace pulse::feed
