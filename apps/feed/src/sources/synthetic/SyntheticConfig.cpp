/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SyntheticConfig.cpp
 * @brief Implementation of SyntheticConfig::createStrategy().
 */

#include <feed/sources/synthetic/SyntheticConfig.hpp>

#include <memory>

#include <feed/sources/synthetic/SyntheticGeneratorStrategy.hpp>

namespace pulse::feed {

UPtrIngestStrategy SyntheticConfig::createStrategy() const {
    return std::make_unique<SyntheticGeneratorStrategy>(*this);
}

} // namespace pulse::feed
