/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  LobsterConfig.cpp
 * @brief Implementation of LobsterConfig::createStrategy().
 */

#include <feed/sources/lobster/LobsterConfig.hpp>

#include <memory>

#include <feed/sources/lobster/LobsterReplayStrategy.hpp>

namespace pulse::feed {

UPtrIngestStrategy LobsterConfig::createStrategy() const {
    return std::make_unique<LobsterReplayStrategy>(inputFile);
}

} // namespace pulse::feed
