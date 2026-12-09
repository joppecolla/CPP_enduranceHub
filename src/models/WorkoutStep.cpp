#include "models/WorkoutStep.h"

#include <stdexcept>

namespace endurancehub {

namespace {
// Eigen schatting, geen gevalideerd model
// Relative cost per minute for zones 1..5 (rough heuristic, tune later)
constexpr double kZoneWeight[6] = {0.0, 0.6, 1.0, 1.8, 3.0, 4.5};
}

WorkoutStep::WorkoutStep()
    : WorkoutStep(StepType::Steady, 0.0, 1, 1) {}

WorkoutStep::WorkoutStep(StepType type, double durationMin, std::uint8_t zone, std::uint8_t repetitions)
    : type_(type), durationMin_(durationMin), zone_(zone), repetitions_(repetitions) {
    if (durationMin < 0.0 || zone < 1 || zone > 5 || repetitions < 1) {
        throw std::invalid_argument("WorkoutStep: invalid duration, zone (1-5) or repetitions");
    }
}

WorkoutStep::WorkoutStep(StepType type, double durationMin)
    : WorkoutStep(type, durationMin, defaultZoneFor(type), 1) {}

double WorkoutStep::totalMinutes() const { return durationMin_ * repetitions_; }

double WorkoutStep::load() const { return totalMinutes() * kZoneWeight[zone_]; }

bool WorkoutStep::isHard() const { return type_ == StepType::Work && zone_ >= 4; }

std::uint8_t WorkoutStep::defaultZoneFor(StepType type) {
    switch (type) {
        case StepType::Work: return 4;
        case StepType::Steady: return 2;
        default: return 1;
    }
}

} // namespace endurancehub
