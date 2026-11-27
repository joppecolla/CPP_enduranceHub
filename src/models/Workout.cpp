#include "models/Workout.h"

namespace endurancehub {

Workout::Workout() : title_("Untitled workout") {}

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
