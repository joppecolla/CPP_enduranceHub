cmake_minimum_required(VERSION 3.16)
project(EnduranceHub VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Kernbibliotheek (modellen, engines en herbruikbare logica)
file(GLOB_RECURSE CORE_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/models/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/models/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engines/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engines/*.h"
)

add_library(endurancehub_core STATIC ${CORE_SOURCES})
target_include_directories(endurancehub_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(endurancehub_core PUBLIC Qt6::Widgets)

# GUI-bestanden
set(UI_SOURCES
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

    src/ui/ReadinessGauge.h
    src/ui/ReadinessGauge.cpp

    src/ui/garmincards.h

    src/ui/sleepdialog.h

    src/models/sleepStorage.h

)

qt_add_executable(EnduranceHub
    src/main.cpp
    ${UI_SOURCES}
    src/models/gearprmodels.h src/models/gearprmodels.cpp
    src/models/buildweathermodels.h src/models/buildweathermodels.cpp
    src/ui/garminUiHelper.h src/ui/garminUiHelper.cpp
    src/models/sleepStorage.h
)

target_include_directories(EnduranceHub PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui"
)
target_link_libraries(EnduranceHub PRIVATE endurancehub_core Qt6::Widgets)

if(MINGW)
    target_compile_options(endurancehub_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(EnduranceHub PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()