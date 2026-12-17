/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IPlaybackState.hpp
 * @brief Definition of the abstract playback state interface.
 */

#pragma once

#include <cstdint>

#include <proto/Commands.hpp>

namespace pulse::feed {

class FeedController;

enum class PlaybackStatus : std::uint8_t {
    Stopped = 0,
    Playing = 1,
    Paused = 2,
    Stepping = 3,
};

class IPlaybackState {
public:
    virtual ~IPlaybackState() = default;

    IPlaybackState(const IPlaybackState&) = delete;
    IPlaybackState& operator=(const IPlaybackState&) = delete;
    IPlaybackState(IPlaybackState&&) = delete;
    IPlaybackState& operator=(IPlaybackState&&) = delete;

    virtual bool onTick(FeedController& controller) = 0;
    virtual void onCommand(FeedController& controller, const proto::FeedCommand& command) = 0;
    virtual PlaybackStatus status() const noexcept = 0;

protected:
    IPlaybackState() = default;
};

} // namespace pulse::feed
