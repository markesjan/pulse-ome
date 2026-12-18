/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  main.cpp
 * @brief Entry point of the pulse_gui live terminal dashboard.
 */

#include <poll.h>
#include <termios.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <exception>
#include <memory>
#include <print>
#include <string_view>
#include <thread>
#include <utility>

#include <bus/ChannelCapacities.hpp>
#include <bus/shm/ShmChannelFactory.hpp>
#include <bus/shm/ShmConfig.hpp>
#include <gui/controller/DashboardController.hpp>
#include <gui/controller/commands/ChangeDepthCommand.hpp>
#include <gui/controller/commands/FeedControlCommand.hpp>
#include <gui/controller/commands/SetSpeedCommand.hpp>
#include <gui/ipc/RemoteEngineProxy.hpp>
#include <gui/ipc/RemoteFeedProxy.hpp>
#include <gui/view/render/tui/TuiRenderer.hpp>
#include <proto/Commands.hpp>

namespace {

volatile std::sig_atomic_t gSignalReceived = 0;

void handleSignal(int /*signal*/) noexcept {
    gSignalReceived = 1;
}

void printUsage() {
    std::print(
        "Usage: pulse_gui\n\n"
        "Attaches to /pulse_outbound (OME) and /pulse_feed_ctrl (Feed) shared memory\n"
        "channels and displays the live terminal dashboard.\n\n"
        "Controls:\n"
        "  p/a/s/x  Play / Pause / Step / Stop feed\n"
        "  +/-      Increase / decrease speed multiplier by 0.5\n"
        "  ]/[      Increase / decrease displayed order book depth by 5\n"
        "  u/r      Undo / Redo last configuration command\n"
        "  q        Quit\n");
}

class TerminalRawGuard {
public:
    TerminalRawGuard() noexcept {
        if (::isatty(STDIN_FILENO) == 0)
            return;
        if (::tcgetattr(STDIN_FILENO, &original) != 0)
            return;

        termios raw = original;
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        if (::tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0)
            active = true;
    }

    ~TerminalRawGuard() {
        if (active)
            (void)::tcsetattr(STDIN_FILENO, TCSANOW, &original);
    }

    TerminalRawGuard(const TerminalRawGuard&) = delete;
    TerminalRawGuard& operator=(const TerminalRawGuard&) = delete;
    TerminalRawGuard(TerminalRawGuard&&) = delete;
    TerminalRawGuard& operator=(TerminalRawGuard&&) = delete;

    bool isTty() const noexcept { return active; }

private:
    termios original{};
    bool active{false};
};

void handleKey(char key,
               pulse::gui::DashboardController& controller,
               pulse::gui::TuiRenderer& renderer) {
    using namespace pulse::gui;
    using pulse::proto::FeedAction;

    switch (key) {
        case 'p':
        case 'P':
            (void)controller.executeCommand(
                std::make_unique<FeedControlCommand>(controller.feedProxy(), FeedAction::Play));
            break;
        case 'a':
        case 'A':
            (void)controller.executeCommand(
                std::make_unique<FeedControlCommand>(controller.feedProxy(), FeedAction::Pause));
            break;
        case 's':
        case 'S':
            (void)controller.executeCommand(
                std::make_unique<FeedControlCommand>(controller.feedProxy(), FeedAction::Step));
            break;
        case 'x':
        case 'X':
            (void)controller.executeCommand(
                std::make_unique<FeedControlCommand>(controller.feedProxy(), FeedAction::Stop));
            break;
        case '+':
        case '=':
            (void)controller.executeCommand(std::make_unique<SetSpeedCommand>(
                controller.model(), controller.feedProxy(),
                controller.model().config().speedMultiplier + 0.5));
            break;
        case '-':
            (void)controller.executeCommand(std::make_unique<SetSpeedCommand>(
                controller.model(), controller.feedProxy(),
                std::max(0.0, controller.model().config().speedMultiplier - 0.5)));
            break;
        case ']':
            (void)controller.executeCommand(std::make_unique<ChangeDepthCommand>(
                controller.model(), controller.model().config().depthLevels + 5));
            break;
        case '[': {
            const std::size_t current = controller.model().config().depthLevels;
            const std::size_t next = current > 5 ? current - 5 : 1;
            (void)controller.executeCommand(
                std::make_unique<ChangeDepthCommand>(controller.model(), next));
            break;
        }
        case 'u':
        case 'U':
            (void)controller.undo();
            break;
        case 'r':
        case 'R':
            (void)controller.redo();
            break;
        case 'q':
        case 'Q':
            renderer.requestClose();
            break;
        default:
            break;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 2) {
            const std::string_view arg{argv[1]};
            if (arg == "-h" || arg == "--help") {
                printUsage();
                return 0;
            }
            printUsage();
            return 1;
        }
        if (argc > 2) {
            printUsage();
            return 1;
        }

        std::signal(SIGINT, handleSignal);
        std::signal(SIGTERM, handleSignal);

        const pulse::bus::ShmChannelFactory<pulse::bus::DEFAULT_CHANNEL_CAPACITIES> attachFactory{
            pulse::bus::ShmOpenMode::Attach, false};

        auto engineProxy =
            std::make_unique<pulse::gui::RemoteEngineProxy>(attachFactory.createEventChannel());
        auto feedProxy =
            std::make_unique<pulse::gui::RemoteFeedProxy>(attachFactory.createCommandChannel());
        auto tui = std::make_unique<pulse::gui::TuiRenderer>();
        auto* tuiPtr = tui.get();

        pulse::gui::DashboardController controller{std::move(engineProxy), std::move(feedProxy),
                                                   std::move(tui)};

        const TerminalRawGuard terminalGuard;
        while (!tuiPtr->shouldClose() && gSignalReceived == 0) {
            controller.stepFrame();

            if (terminalGuard.isTty()) {
                pollfd pfd{.fd = STDIN_FILENO, .events = POLLIN, .revents = 0};
                if (::poll(&pfd, nfds_t{1}, 80) > 0 && (pfd.revents & POLLIN) != 0) {
                    char ch = '\0';
                    if (::read(STDIN_FILENO, &ch, 1) == 1)
                        handleKey(ch, controller, *tuiPtr);
                }
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(80));
            }
        }

        return 0;
    } catch (const std::exception& ex) {
        std::println(stderr, "Error: {}", ex.what());
        return 1;
    }
}
