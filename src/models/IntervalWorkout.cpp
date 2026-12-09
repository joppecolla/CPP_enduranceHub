#include "models/IntervalWorkout.h"

namespace endurancehub {

// Eigen schatting, geen gevalideerd model
// Fast work blocks stress muscles and nervous system more than the raw load shows.
double IntervalWorkout::calculateLoad() const { return baseLoad() * 1.15; }

// 18 h base + 0.75 h per minute spent in zone 4-5
double IntervalWorkout::recoveryHours() const { return 18.0 + hardMinutes() * 0.75; }

} // namespace endurancehub
