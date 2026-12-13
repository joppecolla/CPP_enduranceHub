#include "models/Workout.h"

namespace endurancehub {

Workout::Workout() : title_("Untitled workout") {}

// Vereiste 22: at least 2 parameterized constructors
// Deze constructor krijgt de titel mee. WorkoutLibrary en WorkoutPlan::toWorkout() geven zo bij het
// aanmaken meteen een naam mee: std::make_unique<LsdWorkout>(naam) roept via LsdWorkout(std::string) deze
// constructor op, zodat elke training meteen een herkenbare titel heeft en nooit "Untitled workout" blijft.
Workout::Workout(std::string title) : title_(std::move(title)) {}

void Workout::addStep(const WorkoutStep& step) { steps_.push_back(step); }

double Workout::totalMinutes() const {
    double sum = 0.0;
    for (const WorkoutStep& s : steps_) sum += s.totalMinutes();
    return sum;
}

double Workout::hardMinutes() const {
    double sum = 0.0;
    for (const WorkoutStep& s : steps_) {
        if (s.isHard()) sum += s.totalMinutes();
    }
    return sum;
}

double Workout::baseLoad() const {
    double sum = 0.0;
    for (const WorkoutStep& s : steps_) sum += s.load();
    return sum;
}

} // namespace endurancehub
