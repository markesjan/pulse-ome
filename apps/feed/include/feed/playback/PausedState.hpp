/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PausedState.hpp
 * @brief Definition of the paused playback state.
 */

#pragma once

#include <feed/IPlaybackState.hpp>

namespace pulse::feed {

class PausedState final : public IPlaybackState {
public:
    static PausedState& instance() noexcept;

    bool onTick(FeedController& controller) override;
    void onCommand(FeedController& controller, const proto::FeedCommand& command) override;
    PlaybackStatus status() const noexcept override;

private:
    PausedState() = default;
};

} // namespace pulse::feed
