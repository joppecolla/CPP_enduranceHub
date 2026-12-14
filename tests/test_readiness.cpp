// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan en unit tests voor ReadinessEngine en de trainingsklassen. Geschreven nadat de klassen bestonden;
// ze leggen het gedrag vast zodat een aanpassing van de formules (zie TODO.md) meteen zichtbaar wordt.
// Wat getest wordt, met het verwachte resultaat:
//  - IntervalWorkout is "hard" en heeft 24 harde minuten, LsdWorkout niet; de hersteltijd van de interval ligt tussen 30 en 40 uur;
//  - evaluateDoubleSession: interval + korte duurloop na 24 u met een fris lichaam = Good, interval + 2 u duurloop = Caution,
//    hetzelfde met een moe lichaam = NotAdvised, twee harde sessies 12 u na elkaar = NotAdvised;
//  - totalLoad over een gemengde lijst (IntervalWorkout, LsdWorkout en een nullptr) = som van de eigen formule van elk type;
//  - een negatieve tussentijd en een ongeldige zone gooien std::invalid_argument.
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

// Unit tests for the readiness engine (plain C++, no framework needed)
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>
#include <stdexcept>

#include "engines/ReadinessEngine.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

static IntervalWorkout makeIntervals() {
    IntervalWorkout w("6x4min threshold");
    w.addStep(WorkoutStep(StepType::Warmup, 15));
    w.addStep(WorkoutStep(StepType::Work, 4, 4, 6));
    w.addStep(WorkoutStep(StepType::Recovery, 2, 1, 5));
    w.addStep(WorkoutStep(StepType::Cooldown, 10));
    return w;
}

static LsdWorkout makeLsd(double minutes) {
    LsdWorkout w("easy long run");
    w.addStep(WorkoutStep(StepType::Steady, minutes, 2, 1));
    return w;
}

int main() {
    ReadinessEngine engine;
    RecoverySnapshot good; good.bodyBattery = 80; good.sleepScore = 80; good.soreness = 1;
    RecoverySnapshot bad;  bad.bodyBattery = 25; bad.sleepScore = 40; bad.soreness = 4;

    const IntervalWorkout intervals = makeIntervals();
    const LsdWorkout lsd = makeLsd(120);

    CHECK(intervals.isHard());
    CHECK(!lsd.isHard());
    CHECK(intervals.hardMinutes() == 24.0);
    CHECK(intervals.recoveryHours() > 30.0 && intervals.recoveryHours() < 40.0);

    const LsdWorkout shortEasy = makeLsd(75);

    // Interval then a short easy run next day (24 h gap), fresh body: fine
    CHECK(engine.evaluateDoubleSession(intervals, shortEasy, 24, good).verdict == Verdict::Good);
    // Interval then a 2 h long run next day: possible but risky
    CHECK(engine.evaluateDoubleSession(intervals, lsd, 24, good).verdict == Verdict::Caution);
    // Same plan but tired: not fine
    CHECK(engine.evaluateDoubleSession(intervals, lsd, 24, bad).verdict == Verdict::NotAdvised);
    // Two hard sessions 12 h apart: never fine
    CHECK(engine.evaluateDoubleSession(intervals, intervals, 12, good).verdict == Verdict::NotAdvised);

    // Polymorphism: a mixed list gives the sum of each type's own load formula
    std::vector<std::unique_ptr<Workout>> week;
    week.push_back(std::make_unique<IntervalWorkout>(makeIntervals()));
    week.push_back(std::make_unique<LsdWorkout>(makeLsd(120)));
    week.push_back(nullptr);
    CHECK(engine.totalLoad(week) == intervals.calculateLoad() + lsd.calculateLoad());

    bool thrown = false;
    try { engine.evaluateDoubleSession(intervals, lsd, -1, good); }
    catch (const std::invalid_argument&) { thrown = true; }
    CHECK(thrown);

    thrown = false;
    try { WorkoutStep(StepType::Work, 4, 9, 1); }
    catch (const std::invalid_argument&) { thrown = true; }
    CHECK(thrown);

    if (failures == 0) std::cout << "All tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
