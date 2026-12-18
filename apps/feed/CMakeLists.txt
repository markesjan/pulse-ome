add_library(pulse_feed_lib
        src/FeedConfigLoader.cpp
        src/FeedController.cpp
        src/IxWebSocketClient.cpp
        src/playback/PausedState.cpp
        src/playback/PlayingState.cpp
        src/playback/SteppingState.cpp
        src/playback/StoppedState.cpp
        src/sources/binance/BinanceConfig.cpp
        src/sources/binance/BinanceConfigLoader.cpp
        src/sources/binance/BinanceLiveStrategy.cpp
        src/sources/binance/BinanceWsAdapter.cpp
        src/sources/lobster/LobsterConfig.cpp
        src/sources/lobster/LobsterConfigLoader.cpp
        src/sources/lobster/LobsterReplayStrategy.cpp
        src/sources/synthetic/SyntheticConfig.cpp
        src/sources/synthetic/SyntheticConfigLoader.cpp
        src/sources/synthetic/SyntheticGeneratorStrategy.cpp
)

add_library(pulse::feed ALIAS pulse_feed_lib)

target_include_directories(pulse_feed_lib
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(pulse_feed_lib
        PUBLIC
        pulse::bus
        pulse::proto
        nlohmann_json::nlohmann_json
        PRIVATE
        ixwebsocket::ixwebsocket
        pulse_compiler_flags
)

add_executable(pulse_feed src/main.cpp)
target_link_libraries(pulse_feed
        PRIVATE
        pulse::feed
        pulse_compiler_flags
)

file(GLOB FEED_TEST_SOURCES CONFIGURE_DEPENDS "tests/*.cpp")
add_executable(feed_unit_tests ${FEED_TEST_SOURCES})
target_link_libraries(feed_unit_tests
        PRIVATE
        gmock_main
        pulse::feed
        pulse_compiler_flags
)

include(GoogleTest)
gtest_discover_tests(feed_unit_tests)
