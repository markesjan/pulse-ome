/**
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Jan Markes
 *
 * @file  IEventVisitor.hpp
 * @brief Definition of the Visitor interface for proto::EngineEvent variants.
 */

#pragma once

#include <memory>
#include <variant>

#include <proto/Events.hpp>

namespace pulse::gui {

class IEventVisitor {
public:
    virtual ~IEventVisitor() = default;

    IEventVisitor(const IEventVisitor&) = delete;
    IEventVisitor& operator=(const IEventVisitor&) = delete;
    IEventVisitor(IEventVisitor&&) = delete;
    IEventVisitor& operator=(IEventVisitor&&) = delete;

    virtual void visit(const proto::TradeEvent& event) = 0;
    virtual void visit(const proto::BookDepthEvent& event) = 0;
    virtual void visit(const proto::LatencyTelemetryEvent& event) = 0;
    virtual void visit(const proto::EngineStatusEvent& event) = 0;

protected:
    IEventVisitor() = default;
};

using UPtrEventVisitor = std::unique_ptr<IEventVisitor>;

inline void dispatchEvent(const proto::EngineEvent& event, IEventVisitor& visitor) {
    std::visit([&visitor](const auto& concreteEvent) { visitor.visit(concreteEvent); }, event);
}

} // namespace pulse::gui
