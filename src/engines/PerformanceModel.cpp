#include "engines/PerformanceModel.h"

namespace endurancehub {

// Nog niet geïmplementeerd: de tests in tests/test_performancemodel.cpp falen bewust (TDD, stap rood).
CriticalSpeedFit PerformanceModel::fitCriticalSpeed(const std::vector<PerformanceRecord>&) { return {}; }
double PerformanceModel::predictTimeSec(const CriticalSpeedFit&, double) { return 0.0; }

} // namespace endurancehub
