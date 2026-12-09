#include "models/LsdWorkout.h"

#include <algorithm>

namespace endurancehub {

// Eigen schatting, geen gevalideerd model
// Beyond 90 minutes fatigue builds faster than linearly (glycogen, tendons).
double LsdWorkout::calculateLoad() const {
    const double extra = std::max(0.0, totalMinutes() - 90.0) / 180.0;
    return baseLoad() * (1.0 + extra);
}

// 10 h base + 0.2 h per minute of running
double LsdWorkout::recoveryHours() const { return 10.0 + totalMinutes() * 0.2; }

} // namespace endurancehub
