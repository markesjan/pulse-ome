/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  PlayingState.cpp
 * @brief Implementation of the PlayingState class.
 */

#include <feed/playback/PlayingState.hpp>

#include <feed/FeedController.hpp>
#include <feed/playback/PausedState.hpp>
#include <feed/playback/SteppingState.hpp>
#include <feed/playback/StoppedState.hpp>

namespace pulse::feed {

PlayingState& PlayingState::instance() noexcept {
    static PlayingState state;
    return state;
}

bool PlayingState::onTick(FeedController& controller) {
    const EmitResult result = controller.emitNext(true);
    if (result == EmitResult::Emitted)
        return true;

    if (result == EmitResult::Exhausted || result == EmitResult::ChannelClosed)
        controller.setState(StoppedState::instance());

    return false;
}

void PlayingState::onCommand(FeedController& controller, const proto::FeedCommand& command) {
    switch (command.action) {
        case proto::FeedAction::Pause:
            controller.setState(PausedState::instance());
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

PlaybackStatus PlayingState::status() const noexcept {
    return PlaybackStatus::Playing;
}

} // namespace pulse::feed
