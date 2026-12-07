cmake_minimum_required(VERSION 3.16)
project(EnduranceHub VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

# Kernbibliotheek: modellen, engines en herbruikbare logica
file(GLOB_RECURSE CORE_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/models/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/models/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engines/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engines/*.h"
)

add_library(endurancehub_core STATIC ${CORE_SOURCES})
target_include_directories(endurancehub_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(endurancehub_core PUBLIC Qt6::Widgets Qt6::Network)

# Centrale UI-helper & gedeelde UI-widgets
set(UI_SHARED_SOURCES
    src/ui/garminuihelper.h
    src/ui/garminuihelper.cpp
    src/ui/ReadinessGauge.h
    src/ui/ReadinessGauge.cpp
    src/ui/garmincards.h
    src/ui/garmincards.cpp
    src/ui/sleepdialog.h
    src/ui/sleepdialog.cpp
    src/ui/workoutprofilewidget.h
    src/ui/workoutprofilewidget.cpp
)

# Tabbladen
set(UI_TAB_SOURCES
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/TodayTab.h
    src/ui/TodayTab.cpp
    src/ui/WorkoutBuilderTab.h
    src/ui/WorkoutBuilderTab.cpp
    src/ui/ZonesTab.h
    src/ui/ZonesTab.cpp
    src/ui/RaceSimulatorTab.h
    src/ui/RaceSimulatorTab.cpp
    src/ui/GearPrTab.h
    src/ui/GearPrTab.cpp
    src/ui/BuildWeatherTab.h
    src/ui/BuildWeatherTab.cpp
    src/ui/RoutesJournalTab.h
    src/ui/RoutesJournalTab.cpp
    src/ui/HardwareSyncTab.h
    src/ui/HardwareSyncTab.cpp
    src/ui/RouteMapWidget.h
    src/ui/RouteMapWidget.cpp
)

qt_add_executable(EnduranceHub
    src/main.cpp
    ${UI_SHARED_SOURCES}
    ${UI_TAB_SOURCES}
    src/ui/routemapwidget.h src/ui/routemapwidget.cpp
)

target_include_directories(EnduranceHub PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
)
target_link_libraries(EnduranceHub PRIVATE endurancehub_core Qt6::Widgets Qt6::Network)

if(MINGW)
    target_compile_options(endurancehub_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(EnduranceHub PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()