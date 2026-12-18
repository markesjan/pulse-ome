/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardController.hpp
 * @brief Definition of DashboardController (MVC Controller orchestrating Proxy, Model, and Views).
 */

#pragma once

#include <vector>

#include <gui/controller/CommandHistory.hpp>
#include <gui/ipc/IEngineProxy.hpp>
#include <gui/ipc/IFeedProxy.hpp>
#include <gui/model/DashboardModel.hpp>
#include <gui/model/IEventVisitor.hpp>
#include <gui/view/IRendererBridge.hpp>
#include <gui/view/IView.hpp>
#include <proto/Events.hpp>

namespace pulse::gui {

class DashboardController {
public:
    DashboardController(UPtrEngineProxy engineProxy,
                        UPtrFeedProxy feedProxy,
                        UPtrRendererBridge rendererBridge);

    DashboardController(const DashboardController&) = delete;
    DashboardController& operator=(const DashboardController&) = delete;
    DashboardController(DashboardController&&) = delete;
    DashboardController& operator=(DashboardController&&) = delete;

    void update();
    void renderFrame();
    void stepFrame();
    void run();

    bool executeCommand(UPtrCommand command);
    bool undo();
    bool redo();

    DashboardModel& model() noexcept;
    const DashboardModel& model() const noexcept;
    CommandHistory& history() noexcept;
    IEngineProxy& engineProxy() noexcept;
    IFeedProxy& feedProxy() noexcept;
    IRendererBridge& renderer() noexcept;

private:
    UPtrEngineProxy engine;
    UPtrFeedProxy feed;
    UPtrRendererBridge bridge;
    DashboardModel dashboardModel;
    CommandHistory cmdHistory;
    std::vector<UPtrEventVisitor> visitors;
    std::vector<proto::EngineEvent> eventBatch;
    std::vector<UPtrView> views;
};

} // namespace pulse::gui
