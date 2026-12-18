/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  DashboardController.cpp
 * @brief Implementation of the DashboardController class.
 */

#include <gui/controller/DashboardController.hpp>

#include <memory>
#include <stdexcept>
#include <utility>

#include <gui/model/events/MetricsAggregatorVisitor.hpp>
#include <gui/model/events/OrderBookUpdateVisitor.hpp>
#include <gui/view/panels/ConfigOperatorView.hpp>
#include <gui/view/panels/FeedControlView.hpp>
#include <gui/view/panels/OrderBookView.hpp>
#include <gui/view/panels/TelemetryView.hpp>

namespace pulse::gui {

DashboardController::DashboardController(UPtrEngineProxy engineProxy,
                                         UPtrFeedProxy feedProxy,
                                         UPtrRendererBridge rendererBridge)
    : engine{std::move(engineProxy)},
      feed{std::move(feedProxy)},
      bridge{std::move(rendererBridge)} {
    if (!engine)
        throw std::invalid_argument("Engine proxy must not be null");
    if (!feed)
        throw std::invalid_argument("Feed proxy must not be null");
    if (!bridge)
        throw std::invalid_argument("Renderer bridge must not be null");

    visitors.push_back(std::make_unique<OrderBookUpdateVisitor>(dashboardModel));
    visitors.push_back(std::make_unique<MetricsAggregatorVisitor>(dashboardModel));

    views.push_back(std::make_unique<OrderBookView>());
    views.push_back(std::make_unique<TelemetryView>());
    views.push_back(std::make_unique<FeedControlView>());
    views.push_back(std::make_unique<ConfigOperatorView>());

    for (const UPtrView& view : views)
        dashboardModel.addObserver(view.get());

    dashboardModel.notifyObservers();
}

void DashboardController::update() {
    engine->drainEvents(eventBatch);
    if (eventBatch.empty())
        return;

    for (const proto::EngineEvent& ev : eventBatch)
        for (const UPtrEventVisitor& visitor : visitors)
            dispatchEvent(ev, *visitor);

    dashboardModel.notifyObservers();
}

void DashboardController::renderFrame() {
    bridge->beginFrame();
    for (const UPtrView& view : views)
        view->render(*bridge);
    bridge->endFrame();
}

void DashboardController::stepFrame() {
    update();
    renderFrame();
}

void DashboardController::run() {
    while (!bridge->shouldClose())
        stepFrame();
}

bool DashboardController::executeCommand(UPtrCommand command) {
    return cmdHistory.execute(std::move(command));
}

bool DashboardController::undo() {
    return cmdHistory.undo();
}

bool DashboardController::redo() {
    return cmdHistory.redo();
}

DashboardModel& DashboardController::model() noexcept {
    return dashboardModel;
}

const DashboardModel& DashboardController::model() const noexcept {
    return dashboardModel;
}

CommandHistory& DashboardController::history() noexcept {
    return cmdHistory;
}

IEngineProxy& DashboardController::engineProxy() noexcept {
    return *engine;
}

IFeedProxy& DashboardController::feedProxy() noexcept {
    return *feed;
}

IRendererBridge& DashboardController::renderer() noexcept {
    return *bridge;
}

} // namespace pulse::gui
