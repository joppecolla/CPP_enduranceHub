#ifndef ENDURANCEHUB_PERFORMANCEMODEL_H
#define ENDURANCEHUB_PERFORMANCEMODEL_H

#include <vector>

namespace endurancehub {

// Een eerdere prestatie van de loper: afstand en tijd (bv. een persoonlijk record), met een gewicht dat
// bepaalt hoe zwaar ze meetelt in de fit (1 = normaal; een onzeker of oud record krijgt een lager gewicht).
struct PerformanceRecord {
    double distanceKm = 0.0;
    double timeSec = 0.0;
    double weight = 1.0;
};

// Uitkomst van het Critical Speed-model: afstand = criticalSpeed * tijd + anaerobicDistance.
struct CriticalSpeedFit {
    double criticalSpeedMs = 0.0;       // kritische snelheid in m/s: het tempo dat je lang kunt volhouden
    double anaerobicDistanceM = 0.0;    // D' in meters: de extra afstand die je boven die snelheid kunt doen
    double rSquared = 0.0;              // hoe goed de records op de lijn liggen (1 = perfect)
    int recordCount = 0;
};

// Voorspellingen uit eerdere prestaties, los van de UI zodat ze apart getest kunnen worden.
class PerformanceModel {
public:
    // Fit van het Critical Speed-model (Monod & Scherrer; toegepast op hardlopen) door minstens twee records.
    // Gooit std::invalid_argument bij minder dan twee records, een afstand/tijd/gewicht van 0 of minder, of
    // records die geen lijn bepalen (bv. dezelfde tijd twee keer).
    static CriticalSpeedFit fitCriticalSpeed(const std::vector<PerformanceRecord>& records);

    // Voorspelde tijd in seconden op een afstand: t = (afstand - D') / kritische snelheid.
    // Gooit std::invalid_argument als de afstand niet groter is dan D'.
    static double predictTimeSec(const CriticalSpeedFit& fit, double distanceKm);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_PERFORMANCEMODEL_H
