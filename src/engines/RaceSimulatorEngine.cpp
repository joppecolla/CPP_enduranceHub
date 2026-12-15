#include "engines/RaceSimulatorEngine.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace endurancehub {

namespace {
constexpr double kRiegelExponent = 1.06;   // Riegel (1981)
}

RaceSimulationResult RaceSimulatorEngine::simulate(const RaceSimulationInput& input) {
    const double dist = std::max(0.5, input.distanceKm);
    const double basePace = std::max(120.0, input.basePaceSecPerKm);
    const double baselineTotal = basePace * dist;

    double heatFactor = 0.0;
    if (input.temperatureC > 15.0) {
        const double overC = input.temperatureC - 15.0;
        heatFactor = overC * 0.0038 + std::max(0.0, overC - 10.0) * 0.0022;
    }

    const double windMs = std::max(0.0, input.windSpeedKmh) / 3.6;
    const double runnerMs = 1000.0 / basePace;
    const double relSpeed = std::max(0.5, runnerMs + windMs);
    const double relTailSpeed = std::max(0.5, runnerMs - windMs * 0.5);

    double windFactor = 0.0;
    switch (input.windMode) {
    case WindDirectionMode::Headwind: {
        const double ratio = (relSpeed * relSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.28, 0.0, 0.25);
        break;
    }
    case WindDirectionMode::Crosswind: {
        const double ratio = (relSpeed * relSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.11, 0.0, 0.10);
        break;
    }
    case WindDirectionMode::Tailwind: {
        const double ratio = (relTailSpeed * relTailSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.14, -0.05, 0.0);
        break;
    }
    case WindDirectionMode::Calm:
    default:
        windFactor = 0.0;
        break;
    }

    const double elevMeters = std::max(0, input.elevationGainM);
    const double paceScale = std::clamp(basePace / 300.0, 0.82, 1.25);
    const double elevationDelay = (elevMeters / 100.0) * 11.0 * paceScale;

    const double heatDelay = baselineTotal * heatFactor;
    const double windDelay = baselineTotal * windFactor;

    const double totalSeconds = std::max(60.0, baselineTotal + heatDelay + windDelay + elevationDelay);
    const double adjustedPace = totalSeconds / dist;

    RaceSimulationResult res;
    res.adjustedPaceSecPerKm = adjustedPace;
    res.estimatedTotalSeconds = totalSeconds;
    res.baselineTotalSeconds = baselineTotal;
    res.heatDelaySeconds = heatDelay;
    res.windDelaySeconds = windDelay;
    res.elevationDelaySeconds = elevationDelay;

    const double posHeat = std::max(0.0, heatDelay);
    const double posWind = std::max(0.0, windDelay);
    const double posElev = std::max(0.0, elevationDelay);

    if (posHeat < 5.0 && posWind < 5.0 && posElev < 5.0) {
        res.dominantFactor = "Nauwelijks invloed";
        res.adviceText = "Weer en hoogtemeters doen hier bijna niets; je kunt gewoon op je geplande tempo lopen.";
    } else if (posElev >= posHeat && posElev >= posWind) {
        res.dominantFactor = "Klimwerk";
        res.adviceText = "Klimwerk kost nu de meeste tijd. Hou het rustig omhoog en pak je meters op het vlakke.";
    } else if (posHeat >= posWind && posHeat >= posElev) {
        res.dominantFactor = "Warmte";
        res.adviceText = "Warmte kost nu de meeste tijd. Start iets rustiger dan je doel en blijf goed drinken.";
    } else {
        res.dominantFactor = "Wind";
        res.adviceText = "Wind kost nu de meeste tijd. Zoek beschutting waar het kan en loop op gevoel.";
    }

    return res;
}

// Riegel, P. S. (1981), "Athletic Records and Human Endurance": T2 = T1 * (D2 / D1)^1,06.
// De exponent 1,06 zegt dat je tempo per km trager wordt naarmate de afstand toeneemt (bij 1,0 zou je
// tempo gelijk blijven). Het is een gepubliceerde vuistregel, geen exacte wet: ze klopt het best tussen
// ongeveer 5 km en een marathon en voor getrainde lopers. Rekenvoorbeeld: 10 km in 40:00 geeft op
// 21,0975 km 2400 * 2,10975^1,06 = 5295 s (1:28:15). Getest in tests/test_racesimulator.cpp.
double RaceSimulatorEngine::predictTimeRiegel(double knownDistanceKm, double knownTimeSec, double targetDistanceKm) {
    if (knownDistanceKm <= 0.0 || knownTimeSec <= 0.0 || targetDistanceKm <= 0.0) {
        throw std::invalid_argument("predictTimeRiegel: afstanden en tijd moeten groter dan 0 zijn");
    }
    return knownTimeSec * std::pow(targetDistanceKm / knownDistanceKm, kRiegelExponent);
}

QString RaceSimulatorEngine::formatPaceMinSec(double secPerKm) {
    const int totalSec = std::max(0, static_cast<int>(std::lround(secPerKm)));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return QString("%1:%2 /km")
        .arg(mins)
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString RaceSimulatorEngine::formatDurationHms(double totalSeconds) {
    const int totalSec = std::max(0, static_cast<int>(std::lround(totalSeconds)));
    const int hours = totalSec / 3600;
    const int mins = (totalSec % 3600) / 60;
    const int secs = totalSec % 60;
    if (hours > 0) {
        return QString("%1:%2:%3")
        .arg(hours)
            .arg(mins, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QString("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString RaceSimulatorEngine::formatSignedSeconds(double deltaSeconds) {
    const int rounded = static_cast<int>(std::lround(deltaSeconds));
    if (rounded == 0) {
        return "±0s t.o.v. doel";
    }
    const QString sign = rounded > 0 ? "+" : "-";
    const int absSec = std::abs(rounded);
    const int mins = absSec / 60;
    const int secs = absSec % 60;
    if (mins > 0) {
        return QString("%1%2:%3 t.o.v. doel")
        .arg(sign)
            .arg(mins)
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QString("%1%2s t.o.v. doel").arg(sign).arg(absSec);
}

} // namespace endurancehub
