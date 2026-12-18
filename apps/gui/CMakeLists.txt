add_library(pulse_gui_lib
        src/ipc/RemoteEngineProxy.cpp
        src/ipc/RemoteFeedProxy.cpp
        src/controller/CommandHistory.cpp
        src/controller/DashboardController.cpp
        src/controller/commands/ChangeDepthCommand.cpp
        src/controller/commands/FeedControlCommand.cpp
        src/controller/commands/SetSpeedCommand.cpp
        src/model/DashboardModel.cpp
        src/model/events/MetricsAggregatorVisitor.cpp
        src/model/events/OrderBookUpdateVisitor.cpp
        src/view/panels/ConfigOperatorView.cpp
        src/view/panels/FeedControlView.cpp
        src/view/panels/OrderBookView.cpp
        src/view/panels/TelemetryView.cpp
        src/view/render/headless/HeadlessRenderer.cpp
        src/view/render/tui/TuiRenderer.cpp
)

add_library(pulse::gui ALIAS pulse_gui_lib)

target_include_directories(pulse_gui_lib
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(pulse_gui_lib
        PUBLIC
        pulse::bus
        pulse::proto
        PRIVATE
        pulse_compiler_flags
)

add_executable(pulse_gui src/main.cpp)
target_link_libraries(pulse_gui
        PRIVATE
        pulse::gui
        pulse_compiler_flags
)

file(GLOB GUI_TEST_SOURCES CONFIGURE_DEPENDS "tests/*.cpp")
add_executable(gui_unit_tests ${GUI_TEST_SOURCES})
target_link_libraries(gui_unit_tests
        PRIVATE
        gmock_main
        pulse::gui
        pulse_compiler_flags
)

include(GoogleTest)
gtest_discover_tests(gui_unit_tests)
