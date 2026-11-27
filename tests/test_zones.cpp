// Unit tests for the zone calculator
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "engines/ZoneCalculator.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

int main() {
    ZoneCalculator calc(240.0); // 4:00/km threshold
    const std::vector<Zone> zones = calc.zones();

    CHECK(zones.size() == 5);
    CHECK(zones[3].name == "Threshold");
    CHECK(zones[3].fastestSecPerKm <= 240.0 && 240.0 <= zones[3].slowestSecPerKm);
    for (const Zone& z : zones) CHECK(z.fastestSecPerKm < z.slowestSecPerKm);
    // zones must be ordered from slow (1) to fast (5)
    for (std::size_t i = 1; i < zones.size(); ++i) CHECK(zones[i].slowestSecPerKm <= zones[i - 1].slowestSecPerKm);

    CHECK(ZoneCalculator::formatPace(270.0) == "4:30");
    CHECK(ZoneCalculator::formatPace(245.4) == "4:05");
    CHECK(ZoneCalculator::formatPace(59.6) == "1:00");

    bool thrown = false;
    try { calc.setThresholdPace(30.0); } catch (const std::invalid_argument&) { thrown = true; }
    CHECK(thrown);
    CHECK(calc.thresholdPace() == 240.0); // unchanged after invalid input

    if (failures == 0) std::cout << "All zone tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
