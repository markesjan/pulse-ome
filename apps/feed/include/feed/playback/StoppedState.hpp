/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  StoppedState.hpp
 * @brief Definition of the stopped playback state.
 */

#pragma once

#include <feed/IPlaybackState.hpp>

namespace pulse::feed {

class StoppedState final : public IPlaybackState {
public:
    static StoppedState& instance() noexcept;

    bool onTick(FeedController& controller) override;
    void onCommand(FeedController& controller, const proto::FeedCommand& command) override;
    PlaybackStatus status() const noexcept override;

private:
    StoppedState() = default;
};

} // namespace pulse::feed
