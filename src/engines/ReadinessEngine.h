#ifndef ENDURANCEHUB_READINESSENGINE_H
#define ENDURANCEHUB_READINESSENGINE_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "models/Workout.h"

namespace endurancehub {

struct RecoverySnapshot {

    // Vereiste 37: 2 useful unsigned chars or other better usage of memory efficient type
    // Body Battery, slaapscore (0-100) en spierpijn (1-5) passen ruim in 1 byte (0-255),
    // dus std::uint8_t i.p.v. int (4 bytes). Een negatieve waarde kan zo ook niet.
    std::uint8_t bodyBattery = 70; // 0-100 (Garmin, entered manually or imported)
    std::uint8_t sleepScore = 70;  // 0-100
    std::uint8_t soreness = 1;     // 1 (fresh) - 5 (very sore)
};

enum class Verdict : std::uint8_t { Good, Caution, NotAdvised };

struct DoubleSessionAdvice {
    Verdict verdict = Verdict::Good;
    double neededHours = 0.0;
    double availableHours = 0.0;
    std::string reason;
};

class ReadinessEngine {
public:
    // Vereiste 39: at least 4 useful const references for functions
    // readinessScore, totalLoad en evaluateDoubleSession krijgen RecoverySnapshot, de workoutlijst en
    // beide Workouts als const referentie: geen kopie van grote objecten, en de engine kan ze niet wijzigen.
    double readinessScore(const RecoverySnapshot& snapshot) const;

    // Total load of a list of planned workouts of any type
    double totalLoad(const std::vector<std::unique_ptr<Workout>>& workouts) const;

    // Can workout 'second' follow workout 'first' after 'gapHours'?
    DoubleSessionAdvice evaluateDoubleSession(const Workout& first, const Workout& second,
                                              double gapHours, const RecoverySnapshot& snapshot) const;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_READINESSENGINE_H
