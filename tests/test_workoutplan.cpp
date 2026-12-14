// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan en unit tests voor WorkoutPlan, het model achter de workout-bouwer. Geschreven nadat de klasse
// bestond; ze bewaken de omzetting naar IntervalWorkout/LsdWorkout en de berekening van de duur.
// Alle tijden zijn berekend met drempeltempo 4:00/km (240 s). Dan is het midden van zone 4 gelijk aan
// 246 s/km, dus 1 km in zone 4 duurt 246 / 60 = 4,1 minuten.
// Wat getest wordt, met het verwachte resultaat:
//  1. displayName()                  -> "10/12 Tempoduurloop" (dd/MM + naam)
//  2. setName()                      -> spaties vooraan en achteraan worden verwijderd
//  3. effectiveZone()                -> zonder doel: 2 voor hardlopen, 1 voor de rest; met doel begrensd op 1-5
//  4. stepMinutes()                  -> tijd: zelf; afstand: km x tempo van de zone; lap-knop: 10 min (warm-up/cooldown) of 5
//  5. stepCount() en estimatedMinutes() -> 4 stappen; 4 x (4,1 + 2) + 10 = 34,4 minuten voor warm-up + 4 x (1 km zone 4 + 2 min herstel)
//  6. hasHardSteps()                 -> enkel een hardloopstap in zone 4-5 is hard (zone 3 en een herstelstap in zone 5 niet)
//  7. toWorkout()                    -> IntervalWorkout bij een harde stap, anders LsdWorkout; titel = displayName();
//                                       totale duur = estimatedMinutes(); harde minuten = 4 x 4,1 = 16,4
//  8. blokken bewerken               -> insertBlock voorbij het einde zet achteraan, removeBlock buiten bereik doet niets,
//                                       blockAt buiten bereik gooit std::out_of_range
//  9. operator==                     -> een kopie is gelijk; een andere zone, naam of datum maakt ze ongelijk
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QDate>
#include <QString>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "engines/ZoneCalculator.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"
#include "models/WorkoutPlan.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-9)

// Warm-up (lap-knop) + 4 x (1 km zone 4 + 2 min herstel) + cooldown (lap-knop): een echte intervaltraining.
static WorkoutPlan makeIntervalPlan() {
    WorkoutPlan plan("Intervallen", QDate(2026, 12, 12));
    plan.addBlock(WorkoutPlan::makeStep(StepKind::Warmup));
    plan.addBlock(WorkoutPlan::makeRepeat());
    plan.addBlock(WorkoutPlan::makeStep(StepKind::Cooldown));
    return plan;
}

int main() {
    const ZoneCalculator zones(240.0);

    // 1. displayName
    {
        const WorkoutPlan plan("Tempoduurloop", QDate(2026, 12, 10));
        CHECK(plan.displayName() == "10/12 Tempoduurloop");
    }

    // 2. setName verwijdert spaties
    {
        WorkoutPlan plan;
        plan.setName("  Tempo ");
        CHECK(plan.name() == "Tempo");
    }

    // 3. effectiveZone
    {
        PlanStep run;
        run.kind = StepKind::Run;
        run.targetKind = TargetKind::None;
        CHECK(WorkoutPlan::effectiveZone(run) == 2);

        PlanStep warmup;
        warmup.kind = StepKind::Warmup;
        warmup.targetKind = TargetKind::None;
        CHECK(WorkoutPlan::effectiveZone(warmup) == 1);

        PlanStep high;
        high.targetKind = TargetKind::PaceZone;
        high.targetZone = 9;
        CHECK(WorkoutPlan::effectiveZone(high) == 5);
        high.targetZone = 0;
        CHECK(WorkoutPlan::effectiveZone(high) == 1);
    }

    // 4. stepMinutes
    {
        PlanStep timed;
        timed.durationKind = DurationKind::Time;
        timed.durationValue = 12.5;
        CHECK_NEAR(WorkoutPlan::stepMinutes(timed, zones), 12.5);
        timed.durationValue = -3.0;
        CHECK_NEAR(WorkoutPlan::stepMinutes(timed, zones), 0.0);

        PlanStep distance;
        distance.kind = StepKind::Run;
        distance.durationKind = DurationKind::Distance;
        distance.durationValue = 1.0;
        distance.targetKind = TargetKind::PaceZone;
        distance.targetZone = 4;
        CHECK_NEAR(WorkoutPlan::stepMinutes(distance, zones), 246.0 / 60.0);

        PlanStep lapWarmup;
        lapWarmup.kind = StepKind::Warmup;
        lapWarmup.durationKind = DurationKind::LapButton;
        CHECK_NEAR(WorkoutPlan::stepMinutes(lapWarmup, zones), 10.0);

        PlanStep lapRun;
        lapRun.kind = StepKind::Run;
        lapRun.durationKind = DurationKind::LapButton;
        CHECK_NEAR(WorkoutPlan::stepMinutes(lapRun, zones), 5.0);
    }

    // 5. stepCount en estimatedMinutes
    {
        const WorkoutPlan plan = makeIntervalPlan();
        CHECK(plan.stepCount() == 4);
        CHECK_NEAR(plan.estimatedMinutes(zones), 10.0 + 4.0 * (246.0 / 60.0 + 2.0) + 10.0);
        CHECK(WorkoutPlan().stepCount() == 0);
        CHECK_NEAR(WorkoutPlan().estimatedMinutes(zones), 0.0);
    }

    // 6. hasHardSteps
    {
        CHECK(makeIntervalPlan().hasHardSteps());

        WorkoutPlan easy("Rustig", QDate(2026, 12, 10));
        easy.addBlock(WorkoutPlan::makeStep(StepKind::Run));   // zonder doel: zone 2
        CHECK(!easy.hasHardSteps());

        WorkoutPlan zone3("Tempo", QDate(2026, 12, 10));
        PlanBlock block = WorkoutPlan::makeStep(StepKind::Run);
        block.steps[0].targetKind = TargetKind::PaceZone;
        block.steps[0].targetZone = 3;
        zone3.addBlock(block);
        CHECK(!zone3.hasHardSteps());

        // Een herstelstap telt niet als hard, ook niet met zone 5 als doel
        WorkoutPlan recovery("Herstel", QDate(2026, 12, 10));
        PlanBlock rec = WorkoutPlan::makeStep(StepKind::Recovery);
        rec.steps[0].targetKind = TargetKind::PaceZone;
        rec.steps[0].targetZone = 5;
        recovery.addBlock(rec);
        CHECK(!recovery.hasHardSteps());
    }

    // 7. toWorkout
    {
        const WorkoutPlan hard = makeIntervalPlan();
        const std::unique_ptr<Workout> interval = hard.toWorkout(zones);
        CHECK(dynamic_cast<IntervalWorkout*>(interval.get()) != nullptr);
        CHECK(interval->title() == hard.displayName().toStdString());
        CHECK_NEAR(interval->totalMinutes(), hard.estimatedMinutes(zones));
        CHECK_NEAR(interval->hardMinutes(), 4.0 * (246.0 / 60.0));

        WorkoutPlan easy("Rustig", QDate(2026, 12, 10));
        easy.addBlock(WorkoutPlan::makeStep(StepKind::Run));
        const std::unique_ptr<Workout> lsd = easy.toWorkout(zones);
        CHECK(dynamic_cast<LsdWorkout*>(lsd.get()) != nullptr);
        CHECK(!lsd->isHard());
    }

    // 8. Blokken bewerken
    {
        WorkoutPlan plan("Blokken", QDate(2026, 12, 10));
        plan.addBlock(WorkoutPlan::makeStep(StepKind::Warmup));
        plan.addBlock(WorkoutPlan::makeStep(StepKind::Cooldown));

        plan.insertBlock(99, WorkoutPlan::makeStep(StepKind::Rest));   // voorbij het einde: achteraan
        CHECK(plan.blocks().size() == 3);
        CHECK(plan.blocks().back().steps[0].kind == StepKind::Rest);

        plan.insertBlock(1, WorkoutPlan::makeRepeat());                // ertussen
        CHECK(plan.blocks().size() == 4);
        CHECK(plan.blocks()[1].isRepeat);

        plan.removeBlock(99);                                          // buiten bereik: niets
        CHECK(plan.blocks().size() == 4);
        plan.removeBlock(1);
        CHECK(plan.blocks().size() == 3);

        bool thrown = false;
        try { plan.blockAt(99); } catch (const std::out_of_range&) { thrown = true; }
        CHECK(thrown);
    }

    // 9. operator==
    {
        const WorkoutPlan a = makeIntervalPlan();
        WorkoutPlan copy = a;
        CHECK(a == copy);

        copy.blockAt(1).steps[0].targetZone = 5;
        CHECK(!(a == copy));

        WorkoutPlan renamed = a;
        renamed.setName("Andere naam");
        CHECK(!(a == renamed));

        WorkoutPlan moved = a;
        moved.setDate(QDate(2026, 12, 13));
        CHECK(!(a == moved));
    }

    if (failures == 0) std::cout << "All workout plan tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
