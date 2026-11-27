#include "engines/ZoneCalculator.h"

#include <cmath>
#include <stdexcept>

namespace endurancehub {

namespace {
struct ZoneDefinition {
    const char* name;
    double fastestFactor; // multiplier on threshold pace (seconds/km), < 1 is faster
    double slowestFactor;
};

// Heuristic percentages of threshold pace; adjust to taste
constexpr ZoneDefinition kDefinitions[5] = {
    {"Recovery", 1.29, 1.50},
    {"Easy", 1.14, 1.29},
    {"Steady", 1.06, 1.14},
    {"Threshold", 0.99, 1.06},
    {"Interval", 0.90, 0.99},
};
}

ZoneCalculator::ZoneCalculator() : ZoneCalculator(300.0) {}

ZoneCalculator::ZoneCalculator(double thresholdPaceSecPerKm) : thresholdPaceSecPerKm_(300.0) {
    setThresholdPace(thresholdPaceSecPerKm);
}

void ZoneCalculator::setThresholdPace(double secPerKm) {
    if (secPerKm < 120.0 || secPerKm > 600.0) {
        throw std::invalid_argument("Threshold pace must be between 2:00 and 10:00 per km");
    }
    thresholdPaceSecPerKm_ = secPerKm;
}

std::vector<Zone> ZoneCalculator::zones() const {
    std::vector<Zone> result;
    std::uint8_t number = 1;
    for (const ZoneDefinition& def : kDefinitions) {
        Zone zone;
        zone.number = number++;
        zone.name = def.name;
        zone.fastestSecPerKm = thresholdPaceSecPerKm_ * def.fastestFactor;
        zone.slowestSecPerKm = thresholdPaceSecPerKm_ * def.slowestFactor;
        result.push_back(zone);
    }
    return result;
}

std::string ZoneCalculator::formatPace(double secPerKm) {
    const long total = std::lround(secPerKm);
    const long minutes = total / 60;
    const long seconds = total % 60;
    return std::to_string(minutes) + ":" + (seconds < 10 ? "0" : "") + std::to_string(seconds);
}

} // namespace endurancehub
