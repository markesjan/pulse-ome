/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  StoppedState.cpp
 * @brief Implementation of the StoppedState class.
 */

#include <feed/playback/StoppedState.hpp>

#include <feed/FeedController.hpp>
#include <feed/playback/PlayingState.hpp>
#include <feed/playback/SteppingState.hpp>

namespace pulse::feed {

StoppedState& StoppedState::instance() noexcept {
    static StoppedState state;
    return state;
}

bool StoppedState::onTick(FeedController& /*controller*/) {
    return false;
}

void StoppedState::onCommand(FeedController& controller, const proto::FeedCommand& command) {
    switch (command.action) {
        case proto::FeedAction::Play:
            controller.resetPlayback();
            controller.setState(PlayingState::instance());
            break;
        case proto::FeedAction::Step:
            controller.resetPlayback();
            controller.setState(SteppingState::instance());
            break;
        default:
            break;
    }
}

PlaybackStatus StoppedState::status() const noexcept {
    return PlaybackStatus::Stopped;
}

} // namespace pulse::feed
