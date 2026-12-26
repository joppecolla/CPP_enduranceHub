cmake_minimum_required(VERSION 3.16)
project(EnduranceHub VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network OpenGLWidgets)
# Optioneel: zonder Qt Serial Port bouwt de app gewoon, maar zonder koppeling met het PSoC-bord.
find_package(Qt6 OPTIONAL_COMPONENTS SerialPort)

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
# Eigen (rekenbibliotheek, enkel headers) staat in de repo; SYSTEM zodat onze waarschuwingen niet over Eigens code gaan.
target_include_directories(endurancehub_core SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/eigen")
target_link_libraries(endurancehub_core PUBLIC Qt6::Widgets Qt6::Network)
if(TARGET Qt6::SerialPort)
    target_link_libraries(endurancehub_core PUBLIC Qt6::SerialPort)
    target_compile_definitions(endurancehub_core PUBLIC ENDURANCEHUB_HAS_SERIALPORT)
    message(STATUS "Qt Serial Port gevonden: bordkoppeling (PsocLink) ingeschakeld")
else()
    message(STATUS "Qt Serial Port niet gevonden: de app bouwt zonder bordkoppeling")
endif()

# Centrale UI-helper & gedeelde UI-widgets
set(UI_SHARED_SOURCES
    src/ui/garminUiHelper.h
    src/ui/garminUiHelper.cpp
    src/ui/readinessgauge.h
    src/ui/readinessgauge.cpp
    src/ui/garmincards.h
    src/ui/garmincards.cpp
    src/ui/sleepdialog.h
    src/ui/sleepdialog.cpp
    src/ui/psocpanel.h
    src/ui/psocpanel.cpp
    src/ui/workoutprofilewidget.h
    src/ui/workoutprofilewidget.cpp
    src/ui/surfacewidget3d.h
    src/ui/surfacewidget3d.cpp
)

# Tabbladen
set(UI_TAB_SOURCES
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/TodayTab.h
    src/ui/TodayTab.cpp
    src/ui/workoutbuildertab.h
    src/ui/workoutbuildertab.cpp
    src/ui/ZonesTab.h
    src/ui/ZonesTab.cpp
    src/ui/racesimulatortab.h
    src/ui/racesimulatortab.cpp
    src/ui/gearprtab.h
    src/ui/gearprtab.cpp
    src/ui/buildweathertab.h
    src/ui/buildweathertab.cpp
    src/ui/routesjournaltab.h
    src/ui/routesjournaltab.cpp
    src/ui/hardwaresynctab.h
    src/ui/hardwaresynctab.cpp
    src/ui/routemapwidget.h
    src/ui/routemapwidget.cpp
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
target_link_libraries(EnduranceHub PRIVATE endurancehub_core Qt6::Widgets Qt6::Network Qt6::OpenGLWidgets)

if(MINGW)
    target_compile_options(endurancehub_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(EnduranceHub PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()