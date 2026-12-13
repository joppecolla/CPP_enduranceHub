#ifndef ENDURANCEHUB_ZONECALCULATOR_H
#define ENDURANCEHUB_ZONECALCULATOR_H

#include <cstdint>
#include <string>
#include <vector>

namespace endurancehub {

// Pace range of one training zone, in seconds per km (fastest <= slowest)
struct Zone {
    std::uint8_t number = 1;
    std::string name;
    double fastestSecPerKm = 0.0;
    double slowestSecPerKm = 0.0;
};

// Derives training zones from the threshold pace (LT2 pace)
class ZoneCalculator {
public:
    ZoneCalculator();
    explicit ZoneCalculator(double thresholdPaceSecPerKm);

    void setThresholdPace(double secPerKm);
    double thresholdPace() const { return thresholdPaceSecPerKm_; }

    std::vector<Zone> zones() const;

    // 270.0 -> "4:30"
    static std::string formatPace(double secPerKm);

private:
    // Vereiste 31: useful member variable
    // Het drempeltempo is de enige toestand van ZoneCalculator: zones() rekent alle vijf zones bij elke
    // oproep uit dit ene getal (factor x drempeltempo). Er staat dus niets dubbel opgeslagen en de zones
    // kunnen nooit afwijken van het drempeltempo. Het is private, zodat enkel setThresholdPace() het kan
    // wijzigen en daar het bereik 2:00-10:00 per km controleert.
    double thresholdPaceSecPerKm_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_ZONECALCULATOR_H
