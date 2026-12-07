#ifndef ENDURANCEHUB_RACESIMULATORENGINE_H
#define ENDURANCEHUB_RACESIMULATORENGINE_H

#include <QString>

namespace endurancehub {

// Rekenlogica van de wedstrijdsimulator, los van de UI zodat ze apart getest kan worden.
enum class WindDirectionMode {
    Calm,
    Headwind,
    Crosswind,
    Tailwind
};

struct RaceSimulationInput {
    double distanceKm = 10.0;
    double basePaceSecPerKm = 290.0;
    double temperatureC = 14.0;
    double windSpeedKmh = 10.0;
    WindDirectionMode windMode = WindDirectionMode::Calm;
    int elevationGainM = 50;
};

struct RaceSimulationResult {
    double adjustedPaceSecPerKm = 290.0;
    double estimatedTotalSeconds = 2900.0;
    double baselineTotalSeconds = 2900.0;
    double heatDelaySeconds = 0.0;
    double windDelaySeconds = 0.0;
    double elevationDelaySeconds = 0.0;
    QString dominantFactor = "Nauwelijks invloed";
    QString adviceText;
};

class RaceSimulatorEngine {
public:
    static RaceSimulationResult simulate(const RaceSimulationInput& input);
    static QString formatPaceMinSec(double secPerKm);
    static QString formatDurationHms(double totalSeconds);
    static QString formatSignedSeconds(double deltaSeconds);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_RACESIMULATORENGINE_H
