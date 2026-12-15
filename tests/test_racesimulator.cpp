// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor RaceSimulatorEngine::predictTimeRiegel, de voorspelling van je tijd op een andere afstand.
// Deze test is geschreven VOOR de implementatie: eerst een commit waarin hij faalt, daarna de commit met de formule.
// De formule is die van Riegel (1981): T2 = T1 * (D2 / D1)^1,06, met afstanden in km en tijden in seconden.
// Wat getest wordt, met het verwachte resultaat (zelf uitgerekend vanuit de formule):
//  1. 10 km in 2400 s (40:00) -> halve marathon (21,0975 km): 2400 * 2,10975^1,06 = 5295,37 s (1:28:15)
//  2. 10 km in 2400 s         -> marathon (42,195 km):        2400 * 4,2195^1,06  = 11040,48 s (3:04:00)
//  3. 10 km in 2400 s         -> 5 km:                        2400 * 0,5^1,06     = 1151,12 s (19:11)
//  4. dezelfde afstand geeft dezelfde tijd (2400 s)
//  5. een langere afstand duurt altijd langer en een kortere altijd korter
//  6. een afstand of tijd van 0 of minder is ongeldig -> std::invalid_argument
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "engines/RaceSimulatorEngine.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) < (tol))

template <typename F>
static bool throwsInvalidArgument(F&& call) {
    try { call(); } catch (const std::invalid_argument&) { return true; } catch (...) { return false; }
    return false;
}

int main() {
    // 1-3. Rekenvoorbeelden
    CHECK_NEAR(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 21.0975), 5295.37, 0.01);
    CHECK_NEAR(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 42.195), 11040.48, 0.01);
    CHECK_NEAR(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 5.0), 1151.12, 0.01);

    // 4. Dezelfde afstand
    CHECK_NEAR(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 10.0), 2400.0, 1e-9);

    // 5. Langer duurt langer, korter duurt korter
    CHECK(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 15.0) > 2400.0);
    CHECK(RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, 8.0) < 2400.0);

    // 6. Ongeldige invoer
    CHECK(throwsInvalidArgument([] { RaceSimulatorEngine::predictTimeRiegel(0.0, 2400.0, 10.0); }));
    CHECK(throwsInvalidArgument([] { RaceSimulatorEngine::predictTimeRiegel(10.0, 0.0, 10.0); }));
    CHECK(throwsInvalidArgument([] { RaceSimulatorEngine::predictTimeRiegel(10.0, 2400.0, -5.0); }));

    if (failures == 0) std::cout << "All race simulator tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
