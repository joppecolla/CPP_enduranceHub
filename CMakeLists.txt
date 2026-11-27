cmake_minimum_required(VERSION 3.16)
project(EnduranceHub LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_GUI "Build the Qt GUI" ON)

# Core library: no Qt dependency, so it can be unit tested on its own
add_library(endurancehub_core STATIC
    src/models/WorkoutStep.h     src/models/WorkoutStep.cpp
    src/models/Workout.h         src/models/Workout.cpp
    src/models/IntervalWorkout.h src/models/IntervalWorkout.cpp
    src/models/LsdWorkout.h      src/models/LsdWorkout.cpp
    src/engines/ReadinessEngine.h src/engines/ReadinessEngine.cpp
    src/engines/ZoneCalculator.h  src/engines/ZoneCalculator.cpp
)
target_include_directories(endurancehub_core PUBLIC src)

# Tests
enable_testing()
foreach(test_name test_readiness test_zones)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE endurancehub_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# GUI
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)
    add_executable(EnduranceHub
            src/main.cpp
            src/ui/MainWindow.h     src/ui/MainWindow.cpp
            src/ui/ReadinessGauge.h src/ui/ReadinessGauge.cpp
            src/ui/TodayTab.h       src/ui/TodayTab.cpp
            src/ui/ZonesTab.h       src/ui/ZonesTab.cpp
        )
    target_link_libraries(EnduranceHub PRIVATE endurancehub_core Qt6::Widgets)
endif()
