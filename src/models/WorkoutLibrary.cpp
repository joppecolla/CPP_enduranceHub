#include "models/WorkoutLibrary.h"

#include <algorithm>
#include <cstdint>

#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"

namespace endurancehub {

std::vector<std::string> WorkoutLibrary::presetNames() {
    return {"LSD Duurloop 75 min", "LT2 Drempel 4x8 min", "Heuvel / Kracht 50 min"};
}

std::unique_ptr<Workout> WorkoutLibrary::createPreset(int index) {
    const std::vector<std::string> names = presetNames();
    const int safeIndex = std::clamp(index, 0, static_cast<int>(names.size()) - 1);
    const std::string& name = names[static_cast<std::size_t>(safeIndex)];

    switch (safeIndex) {
        case 0: {
            auto lsd = std::make_unique<LsdWorkout>(name);
            lsd->addStep(WorkoutStep(StepType::Warmup, 10.0));
            lsd->addStep(WorkoutStep(StepType::Steady, 60.0, 2));
            lsd->addStep(WorkoutStep(StepType::Cooldown, 5.0));
            return lsd;
        }
        case 1: {
            auto lt2 = std::make_unique<IntervalWorkout>(name);
            lt2->addStep(WorkoutStep(StepType::Warmup, 15.0));
            lt2->addStep(WorkoutStep(StepType::Work, 8.0, 4, 4));
            lt2->addStep(WorkoutStep(StepType::Recovery, 2.0, 1, 4));
            lt2->addStep(WorkoutStep(StepType::Cooldown, 10.0));
            return lt2;
        }
        default: {
            auto hills = std::make_unique<IntervalWorkout>(name);
            hills->addStep(WorkoutStep(StepType::Warmup, 15.0));
            hills->addStep(WorkoutStep(StepType::Work, 1.5, 5, 8));
            hills->addStep(WorkoutStep(StepType::Recovery, 2.0, 1, 8));
            hills->addStep(WorkoutStep(StepType::Cooldown, 7.0));
            return hills;
        }
    }
}

std::unique_ptr<Workout> WorkoutLibrary::fromSession(int typeIndex, int durationMin) {
    const double total = std::max(10, durationMin);
    const double warmup = std::min(15.0, total * 0.25);
    const double cooldown = total * 0.10;
    const double core = total - warmup - cooldown;

    switch (typeIndex) {
        case 1: { // Drempel / Tempo: één lang blok in zone 4
            auto tempo = std::make_unique<IntervalWorkout>("Drempel / Tempo vandaag");
            tempo->addStep(WorkoutStep(StepType::Warmup, warmup));
            tempo->addStep(WorkoutStep(StepType::Work, core, 4));
            tempo->addStep(WorkoutStep(StepType::Cooldown, cooldown));
            return tempo;
        }
        case 2: { // Interval: blokken van 3 min zone 5 met 2 min herstel
            const auto reps = static_cast<std::uint8_t>(std::clamp(static_cast<int>(core / 5.0), 1, 255));
            auto interval = std::make_unique<IntervalWorkout>("Interval vandaag");
            interval->addStep(WorkoutStep(StepType::Warmup, warmup));
            interval->addStep(WorkoutStep(StepType::Work, 3.0, 5, reps));
            interval->addStep(WorkoutStep(StepType::Recovery, 2.0, 1, reps));
            // Cooldown vangt de restminuten op, zodat de totale duur klopt met wat je invoerde.
            interval->addStep(WorkoutStep(StepType::Cooldown, std::max(0.0, total - warmup - reps * 5.0)));
            return interval;
        }
        case 3: { // Herstel: alles rustig in zone 1
            auto recovery = std::make_unique<LsdWorkout>("Herstelloop vandaag");
            recovery->addStep(WorkoutStep(StepType::Steady, total, 1));
            return recovery;
        }
        case 4: { // Fietstraining: aeroob in zone 2
            auto bike = std::make_unique<LsdWorkout>("Fietstraining vandaag");
            bike->addStep(WorkoutStep(StepType::Steady, total, 2));
            return bike;
        }
        default: { // Duurloop (LSD)
            auto lsd = std::make_unique<LsdWorkout>("Duurloop vandaag");
            lsd->addStep(WorkoutStep(StepType::Warmup, warmup));
            lsd->addStep(WorkoutStep(StepType::Steady, core, 2));
            lsd->addStep(WorkoutStep(StepType::Cooldown, cooldown));
            return lsd;
        }
    }
}

} // namespace endurancehub
