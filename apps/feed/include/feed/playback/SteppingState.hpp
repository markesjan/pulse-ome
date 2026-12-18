/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SteppingState.hpp
 * @brief Definition of the single-step playback state.
 */

#pragma once

#include <feed/IPlaybackState.hpp>

namespace pulse::feed {

class SteppingState final : public IPlaybackState {
public:
    static SteppingState& instance() noexcept;

    bool onTick(FeedController& controller) override;
    void onCommand(FeedController& controller, const proto::FeedCommand& command) override;
    PlaybackStatus status() const noexcept override;

private:
    SteppingState() = default;
};

} // namespace pulse::feed
