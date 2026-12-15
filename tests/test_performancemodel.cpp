// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor PerformanceModel: het Critical Speed-model dat uit je persoonlijke records je kritische snelheid
// en D' berekent. Deze test is geschreven VOOR de implementatie: eerst een commit waarin hij faalt, daarna de
// commit met de code.
// Het model: afstand (m) = kritische snelheid (m/s) * tijd (s) + D' (m). Alle voorbeelden hieronder komen uit een
// loper met kritische snelheid 4,0 m/s (4:10 per km) en D' = 200 m. Dan geldt tijd = (afstand - 200) / 4:
//   5 km -> 1200 s, 10 km -> 2450 s, 21,0975 km -> 5224,375 s, 42,195 km -> 10498,75 s.
// Wat getest wordt, met het verwachte resultaat:
//  1. drie records die exact op de lijn liggen    -> snelheid 4,0 m/s, D' 200 m, R^2 = 1
//  2. twee records zijn genoeg                    -> dezelfde uitkomst (4,0 m/s, 200 m)
//  3. records met afwijking (ruis)                -> snelheid dichtbij 4, maar R^2 kleiner dan 1 en groter dan 0,9
//  4. gewichten: een record met bijna gewicht 0 telt niet mee, ook al is het een uitschieter
//  5. voorspelling                                 -> marathon (42,195 km): (42195 - 200) / 4 = 10498,75 s
//  6. ongeldige invoer -> std::invalid_argument: één record, afstand of tijd of gewicht van 0, dezelfde tijd twee
//     keer (geen lijn), en een voorspelling op een afstand die niet groter is dan D'
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "engines/PerformanceModel.h"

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
    // 1. Records exact op de lijn
    {
        const std::vector<PerformanceRecord> records = {{5.0, 1200.0}, {10.0, 2450.0}, {21.0975, 5224.375}};
        const CriticalSpeedFit fit = PerformanceModel::fitCriticalSpeed(records);
        CHECK_NEAR(fit.criticalSpeedMs, 4.0, 1e-6);
        CHECK_NEAR(fit.anaerobicDistanceM, 200.0, 1e-3);
        CHECK_NEAR(fit.rSquared, 1.0, 1e-9);
        CHECK(fit.recordCount == 3);

        // 5. Voorspelling
        CHECK_NEAR(PerformanceModel::predictTimeSec(fit, 42.195), 10498.75, 0.01);
    }

    // 2. Twee records zijn genoeg
    {
        const std::vector<PerformanceRecord> records = {{5.0, 1200.0}, {10.0, 2450.0}};
        const CriticalSpeedFit fit = PerformanceModel::fitCriticalSpeed(records);
        CHECK_NEAR(fit.criticalSpeedMs, 4.0, 1e-6);
        CHECK_NEAR(fit.anaerobicDistanceM, 200.0, 1e-3);
    }

    // 3. Ruis: het tweede en derde record wijken af van de lijn
    {
        const std::vector<PerformanceRecord> records = {{5.0, 1200.0}, {10.0, 2500.0}, {21.0975, 5200.0}};
        const CriticalSpeedFit fit = PerformanceModel::fitCriticalSpeed(records);
        CHECK(fit.criticalSpeedMs > 3.5 && fit.criticalSpeedMs < 4.5);
        CHECK(fit.rSquared < 1.0);
        CHECK(fit.rSquared > 0.9);
    }

    // 4. Gewichten: de uitschieter (21 km in 9000 s) telt bijna niet mee
    {
        const std::vector<PerformanceRecord> records = {{5.0, 1200.0, 1.0}, {10.0, 2450.0, 1.0}, {21.0975, 9000.0, 1e-9}};
        const CriticalSpeedFit fit = PerformanceModel::fitCriticalSpeed(records);
        CHECK_NEAR(fit.criticalSpeedMs, 4.0, 1e-3);
        CHECK_NEAR(fit.anaerobicDistanceM, 200.0, 0.5);
    }

    // 6. Ongeldige invoer
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({{10.0, 2450.0}}); }));
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({}); }));
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({{0.0, 1200.0}, {10.0, 2450.0}}); }));
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({{5.0, 0.0}, {10.0, 2450.0}}); }));
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({{5.0, 1200.0, 0.0}, {10.0, 2450.0}}); }));
    // Dezelfde tijd twee keer bepaalt geen lijn
    CHECK(throwsInvalidArgument([] { PerformanceModel::fitCriticalSpeed({{5.0, 1200.0}, {10.0, 1200.0}}); }));
    {
        const CriticalSpeedFit fit{4.0, 200.0, 1.0, 3};
        CHECK(throwsInvalidArgument([&] { PerformanceModel::predictTimeSec(fit, 0.1); }));   // 100 m < D' = 200 m
    }

    if (failures == 0) std::cout << "All performance model tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
