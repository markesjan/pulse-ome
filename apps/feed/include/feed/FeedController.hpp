/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedController.hpp
 * @brief Definition of the FeedController orchestrating ingestion and playback state.
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <stop_token>

#include <bus/IChannelFactory.hpp>
#include <feed/IIngestionStrategy.hpp>
#include <feed/IPlaybackState.hpp>
#include <proto/Commands.hpp>
#include <proto/Messages.hpp>
#include <proto/Types.hpp>

namespace pulse::feed {

enum class EmitResult : std::uint8_t {
    Emitted = 0,
    PacingWait = 1,
    Backpressure = 2,
    NoData = 3,
    Exhausted = 4,
    ChannelClosed = 5,
};

class FeedController {
public:
    FeedController(UPtrIngestStrategy ingestStrategy,
                   bus::UPtrOrderChannel outChannel,
                   bus::UPtrCommandChannel ctrlChannel);

    FeedController(const FeedController&) = delete;
    FeedController& operator=(const FeedController&) = delete;
    FeedController(FeedController&&) = delete;
    FeedController& operator=(FeedController&&) = delete;

    bool tick();
    void applyCommand(const proto::FeedCommand& command);
    void run(std::stop_token stopToken);

    PlaybackStatus status() const noexcept;
    double speedMultiplier() const noexcept;

    void setState(IPlaybackState& nextState) noexcept;
    EmitResult emitNext(bool respectPacing);
    void resetPlayback();
    void resetPacing() noexcept;

private:
    UPtrIngestStrategy strategy;
    bus::UPtrOrderChannel orderChannel;
    bus::UPtrCommandChannel commandChannel;
    IPlaybackState* currState;
    double speed{0.0};
    std::optional<proto::OrderMessage> pendingMessage;
    std::optional<proto::Timestamp> lastMsgTimestamp;
    std::chrono::steady_clock::time_point lastEmitTime{};
};

} // namespace pulse::feed
