/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  ISourceConfig.hpp
 * @brief Definition of abstract source configuration with Factory Method for strategy creation.
 */

#pragma once

#include <memory>

#include <feed/IIngestionStrategy.hpp>

namespace pulse::feed {

class ISourceConfig {
public:
    virtual ~ISourceConfig() = default;

    [[nodiscard]] virtual UPtrIngestStrategy createStrategy() const = 0;

protected:
    ISourceConfig() = default;
    ISourceConfig(const ISourceConfig&) = default;
    ISourceConfig& operator=(const ISourceConfig&) = default;
    ISourceConfig(ISourceConfig&&) = default;
    ISourceConfig& operator=(ISourceConfig&&) = default;
};

using UPtrSourceConfig = std::unique_ptr<ISourceConfig>;

} // namespace pulse::feed
