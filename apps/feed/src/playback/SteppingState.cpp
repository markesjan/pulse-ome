/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  SteppingState.cpp
 * @brief Implementation of the SteppingState class.
 */

#include <feed/playback/SteppingState.hpp>

#include <feed/FeedController.hpp>
#include <feed/playback/PausedState.hpp>
#include <feed/playback/PlayingState.hpp>
#include <feed/playback/StoppedState.hpp>

namespace pulse::feed {

SteppingState& SteppingState::instance() noexcept {
    static SteppingState state;
    return state;
}

bool SteppingState::onTick(FeedController& controller) {
    const EmitResult result = controller.emitNext(false);
    if (result == EmitResult::Emitted) {
        controller.setState(PausedState::instance());
        return true;
    }

    if (result == EmitResult::Exhausted || result == EmitResult::ChannelClosed)
        controller.setState(StoppedState::instance());

    return false;
}

void SteppingState::onCommand(FeedController& controller, const proto::FeedCommand& command) {
    switch (command.action) {
        case proto::FeedAction::Play:
            controller.resetPacing();
            controller.setState(PlayingState::instance());
            break;
        case proto::FeedAction::Pause:
            controller.setState(PausedState::instance());
            break;
        case proto::FeedAction::Stop:
            controller.resetPlayback();
            controller.setState(StoppedState::instance());
            break;
        default:
            break;
    }
}

PlaybackStatus SteppingState::status() const noexcept {
    return PlaybackStatus::Stepping;
}

} // namespace pulse::feed
