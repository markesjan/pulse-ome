/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PausedState.cpp
 * @brief Implementation of the PausedState class.
 */

#include <feed/playback/PausedState.hpp>

#include <feed/FeedController.hpp>
#include <feed/playback/PlayingState.hpp>
#include <feed/playback/SteppingState.hpp>
#include <feed/playback/StoppedState.hpp>

namespace pulse::feed {

PausedState& PausedState::instance() noexcept {
    static PausedState state;
    return state;
}

bool PausedState::onTick(FeedController& /*controller*/) {
    return false;
}

void PausedState::onCommand(FeedController& controller, const proto::FeedCommand& command) {
    switch (command.action) {
        case proto::FeedAction::Play:
            controller.resetPacing();
            controller.setState(PlayingState::instance());
            break;
        case proto::FeedAction::Step:
            controller.setState(SteppingState::instance());
            break;
        case proto::FeedAction::Stop:
            controller.resetPlayback();
            controller.setState(StoppedState::instance());
            break;
        default:
            break;
    }
}

PlaybackStatus PausedState::status() const noexcept {
    return PlaybackStatus::Paused;
}

} // namespace pulse::feed
