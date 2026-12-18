/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PlayingState.hpp
 * @brief Definition of the playing playback state.
 */

#pragma once

#include <feed/IPlaybackState.hpp>

namespace pulse::feed {

class PlayingState final : public IPlaybackState {
public:
    static PlayingState& instance() noexcept;

    bool onTick(FeedController& controller) override;
    void onCommand(FeedController& controller, const proto::FeedCommand& command) override;
    PlaybackStatus status() const noexcept override;

private:
    PlayingState() = default;
};

} // namespace pulse::feed
