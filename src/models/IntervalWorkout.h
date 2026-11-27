#ifndef ENDURANCEHUB_INTERVALWORKOUT_H
#define ENDURANCEHUB_INTERVALWORKOUT_H

#include "models/Workout.h"

namespace endurancehub {

// Vereiste 4: useful and correct inheritance (explain why)
// Een intervaltraining IS een Workout (is-a): ze hergebruikt stappen, totale duur en harde minuten
// van de basisklasse en voegt alleen toe wat anders is: een eigen belastingsformule (neurale
// belasting van snelle blokken) en een eigen hersteltijd.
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
