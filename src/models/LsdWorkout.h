#ifndef ENDURANCEHUB_LSDWORKOUT_H
#define ENDURANCEHUB_LSDWORKOUT_H

#include "models/Workout.h"

namespace endurancehub {

// LSD = Long Slow Distance
// Eigen schatting, geen gevalideerd model
// Vereiste 4: useful and correct inheritance (explain why)
// Een lange duurloop IS een Workout (is-a): ze erft stappen en duur van de basisklasse en overschrijft
// enkel calculateLoad() (belasting stijgt extra na 90 minuten) en recoveryHours() = 10 u + 0.2 u per minuut.
class LsdWorkout : public Workout {
public:
    LsdWorkout() = default;
    explicit LsdWorkout(std::string title) : Workout(std::move(title)) {}

    double calculateLoad() const override;
    double recoveryHours() const override;
    std::string typeName() const override { return "LSD"; }
};

} // namespace endurancehub

#endif // ENDURANCEHUB_LSDWORKOUT_H
