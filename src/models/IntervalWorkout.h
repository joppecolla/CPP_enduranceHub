#ifndef ENDURANCEHUB_INTERVALWORKOUT_H
#define ENDURANCEHUB_INTERVALWORKOUT_H

#include "models/Workout.h"

namespace endurancehub {

// Eigen schatting, geen gevalideerd model
// Vereiste 4: useful and correct inheritance (explain why)
// Een intervaltraining IS een Workout (is-a): ze hergebruikt steps(), totalMinutes() en hardMinutes()
// uit de basisklasse en overschrijft alleen wat anders is: calculateLoad() = baseLoad() * 1.15 omdat
// snelle blokken zwaarder wegen, en recoveryHours() = 18 u + 0.75 u per minuut in zone 4-5.
class IntervalWorkout : public Workout {
public:
    IntervalWorkout() = default;
    explicit IntervalWorkout(std::string title) : Workout(std::move(title)) {}

    double calculateLoad() const override;
    double recoveryHours() const override;
    std::string typeName() const override { return "Interval"; }
};

} // namespace endurancehub

#endif // ENDURANCEHUB_INTERVALWORKOUT_H
