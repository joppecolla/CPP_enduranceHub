#ifndef ENDURANCEHUB_LSDWORKOUT_H
#define ENDURANCEHUB_LSDWORKOUT_H

#include "models/Workout.h"

namespace endurancehub {

// Long Slow Distance
// Vereiste 4: useful and correct inheritance (explain why)
// Een lange duurloop IS een Workout (is-a). Ze erft alles van de basisklasse en overschrijft enkel
// de belasting (stijgt sneller na 90 minuten) en hersteltijd (vooral afhankelijk van totale duur).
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
