# Unit tests: elke test is een klein programma dat 0 teruggeeft als alles slaagt.
# Bouwen en draaien: cmake --build build, daarna ctest --test-dir build

add_executable(test_zones test_zones.cpp)
target_link_libraries(test_zones PRIVATE endurancehub_core)
add_test(NAME zones COMMAND test_zones)

add_executable(test_readiness test_readiness.cpp)
target_link_libraries(test_readiness PRIVATE endurancehub_core)
add_test(NAME readiness COMMAND test_readiness)

add_executable(test_workoutstorage test_workoutstorage.cpp)
target_link_libraries(test_workoutstorage PRIVATE endurancehub_core)
add_test(NAME workoutstorage COMMAND test_workoutstorage)

add_executable(test_workoutplan test_workoutplan.cpp)
target_link_libraries(test_workoutplan PRIVATE endurancehub_core)
add_test(NAME workoutplan COMMAND test_workoutplan)

add_executable(test_psocprotocol test_psocprotocol.cpp)
target_link_libraries(test_psocprotocol PRIVATE endurancehub_core)
add_test(NAME psocprotocol COMMAND test_psocprotocol)

add_executable(test_psoclink test_psoclink.cpp)
target_link_libraries(test_psoclink PRIVATE endurancehub_core)
add_test(NAME psoclink COMMAND test_psoclink)

add_executable(test_racesimulator test_racesimulator.cpp)
target_link_libraries(test_racesimulator PRIVATE endurancehub_core)
add_test(NAME racesimulator COMMAND test_racesimulator)

add_executable(test_performancemodel test_performancemodel.cpp)
target_link_libraries(test_performancemodel PRIVATE endurancehub_core)
add_test(NAME performancemodel COMMAND test_performancemodel)

add_executable(test_demodata test_demodata.cpp)
target_link_libraries(test_demodata PRIVATE endurancehub_core)
add_test(NAME demodata COMMAND test_demodata)

add_executable(test_datalocation test_datalocation.cpp)
target_link_libraries(test_datalocation PRIVATE endurancehub_core)
add_test(NAME datalocation COMMAND test_datalocation)

add_executable(test_intervalsparser test_intervalsparser.cpp)
target_link_libraries(test_intervalsparser PRIVATE endurancehub_core)
add_test(NAME intervalsparser COMMAND test_intervalsparser)

add_executable(test_wellness test_wellness.cpp)
target_link_libraries(test_wellness PRIVATE endurancehub_core)
add_test(NAME wellness COMMAND test_wellness)

add_executable(test_weathersurface test_weathersurface.cpp)
target_link_libraries(test_weathersurface PRIVATE endurancehub_core)
add_test(NAME weathersurface COMMAND test_weathersurface)
