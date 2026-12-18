/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  FeedController.cpp
 * @brief Implementation of the FeedController class.
 */

#include <feed/FeedController.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <bus/Backoff.hpp>
#include <feed/playback/StoppedState.hpp>

namespace pulse::feed {

FeedController::FeedController(UPtrIngestStrategy ingestStrategy,
                               bus::UPtrOrderChannel outChannel,
                               bus::UPtrCommandChannel ctrlChannel)
    : strategy{std::move(ingestStrategy)},
      orderChannel{std::move(outChannel)},
      commandChannel{std::move(ctrlChannel)},
      currState{&StoppedState::instance()} {
    if (!strategy)
        throw std::invalid_argument("Ingestion strategy must not be null");
    if (!orderChannel)
        throw std::invalid_argument("Order channel must not be null");
    if (!commandChannel)
        throw std::invalid_argument("Command channel must not be null");
}

bool FeedController::tick() {
    proto::FeedCommand cmd{};
    const bool hadCmd = commandChannel->tryPop(cmd);
    if (hadCmd)
        applyCommand(cmd);

    const bool emitted = currState->onTick(*this);
    return hadCmd || emitted;
}

void FeedController::applyCommand(const proto::FeedCommand& command) {
    if (command.action == proto::FeedAction::SetSpeed) {
        if (std::isfinite(command.speedMultiplier) && command.speedMultiplier >= 0.0) {
            speed = command.speedMultiplier;
            resetPacing();
        }
        return;
    }

    if (command.action == proto::FeedAction::Invalid ||
        command.action == proto::FeedAction::ChangeStrategy)
        return;

    currState->onCommand(*this, command);
}

void FeedController::run(std::stop_token stopToken) {
    std::size_t spinCount = 0;
    while (!stopToken.stop_requested() && !orderChannel->isClosed()) {
        if (tick())
            spinCount = 0;
        else
            bus::backoff(spinCount);
    }
}

PlaybackStatus FeedController::status() const noexcept {
    return currState->status();
}

double FeedController::speedMultiplier() const noexcept {
    return speed;
}

void FeedController::setState(IPlaybackState& nextState) noexcept {
    currState = &nextState;
}

EmitResult FeedController::emitNext(bool respectPacing) {
    if (orderChannel->isClosed())
        return EmitResult::ChannelClosed;

    if (!pendingMessage.has_value()) {
        pendingMessage = strategy->next();
        if (!pendingMessage.has_value())
            return strategy->isExhausted() ? EmitResult::Exhausted : EmitResult::NoData;
    }

    if (respectPacing && speed > 0.0 && lastMsgTimestamp.has_value() &&
        pendingMessage->timestamp > *lastMsgTimestamp) {
        const proto::Timestamp deltaNs = pendingMessage->timestamp - *lastMsgTimestamp;
        const double requiredWaitNs = static_cast<double>(deltaNs) / speed;
        const auto elapsed = std::chrono::steady_clock::now() - lastEmitTime;
        const double elapsedNs = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count());
        if (elapsedNs < requiredWaitNs)
            return EmitResult::PacingWait;
    }

    if (!orderChannel->tryPush(*pendingMessage))
        return orderChannel->isClosed() ? EmitResult::ChannelClosed : EmitResult::Backpressure;

    lastMsgTimestamp = pendingMessage->timestamp;
    lastEmitTime = std::chrono::steady_clock::now();
    pendingMessage.reset();
    return EmitResult::Emitted;
}

void FeedController::resetPlayback() {
    strategy->reset();
    pendingMessage.reset();
    lastMsgTimestamp.reset();
}

void FeedController::resetPacing() noexcept {
    lastMsgTimestamp.reset();
}

} // namespace pulse::feed
