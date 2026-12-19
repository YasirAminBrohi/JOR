cmake_minimum_required(VERSION 3.24)
project(JOR VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if (NOT WIN32)
  message(FATAL_ERROR "JOR uses WASAPI and must be built on Windows.")
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets Svg SvgWidgets)

add_library(duosound_core
  src/audio/AudioBuffer.cpp
  src/audio/AudioResampler.cpp
  src/audio/AudioDistributor.cpp
  src/audio/AudioCapture.cpp
  src/audio/AudioRenderer.cpp
  src/audio/AudioSynchronizer.cpp
  src/audio/AudioEngine.cpp
  src/audio/RoutingSession.cpp
  src/audio/SettingsRoutingJournal.cpp
  src/devices/DeviceManager.cpp
  src/devices/BluetoothManager.cpp
  src/devices/WindowsAudioRouting.cpp
  src/utils/Logger.cpp
  src/utils/ConfigManager.cpp
)
target_include_directories(duosound_core PUBLIC include)
target_compile_definitions(duosound_core PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(duosound_core PUBLIC Qt6::Core PRIVATE ole32 uuid avrt ksuser)
if (MSVC)
  target_compile_options(duosound_core PRIVATE /W4 /permissive-)
else()
  target_compile_options(duosound_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(DuoSound WIN32
  src/main.cpp src/ui/MainWindow.cpp src/ui/DeviceCard.cpp src/ui/SettingsWindow.cpp src/ui/AudioRoutingView.cpp src/ui/Branding.cpp resources/jor.rc
  include/DuoSound/MainWindow.h include/DuoSound/DeviceCard.h include/DuoSound/SettingsWindow.h include/DuoSound/AudioRoutingView.h resources/assets.qrc)
target_link_libraries(DuoSound PRIVATE duosound_core Qt6::Gui Qt6::Widgets Qt6::Svg Qt6::SvgWidgets)
set_target_properties(DuoSound PROPERTIES OUTPUT_NAME JOR)

add_executable(duosound-cli src/cli_main.cpp)
target_link_libraries(duosound-cli PRIVATE duosound_core)
set_target_properties(duosound-cli PROPERTIES OUTPUT_NAME jor-cli)

enable_testing()
add_executable(duosound-tests tests/AudioCoreTests.cpp)
target_link_libraries(duosound-tests PRIVATE duosound_core)
add_test(NAME audio_core COMMAND duosound-tests)
add_executable(jor-routing-tests tests/RoutingSessionTests.cpp)
target_link_libraries(jor-routing-tests PRIVATE duosound_core)
add_test(NAME routing_session COMMAND jor-routing-tests)
add_executable(jor-ui-tests tests/RoutingViewTests.cpp src/ui/AudioRoutingView.cpp include/DuoSound/AudioRoutingView.h resources/assets.qrc)
target_include_directories(jor-ui-tests PRIVATE include)
target_link_libraries(jor-ui-tests PRIVATE Qt6::Widgets Qt6::Svg)
add_test(NAME routing_view COMMAND jor-ui-tests)
set_tests_properties(routing_view PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

install(TARGETS DuoSound RUNTIME DESTINATION .)
