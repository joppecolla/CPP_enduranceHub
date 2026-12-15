#ifndef ENDURANCEHUB_PERFORMANCEMODEL_H
#define ENDURANCEHUB_PERFORMANCEMODEL_H

#include <QString>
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

enum class PredictionModel { CriticalSpeed, Riegel };

// Uitkomst van predictFromRecords: de voorspelde tijd en hoe ze tot stand kwam.
struct RacePrediction {
    double timeSec = 0.0;
    PredictionModel model = PredictionModel::Riegel;
    int recordsUsed = 0;                // bij Critical Speed: de records in de fit; bij Riegel: 1
    CriticalSpeedFit fit;               // enkel ingevuld bij Critical Speed
    double basisDistanceKm = 0.0;       // bij Riegel: de afstand van het record waarvan vertrokken is
};

// Voorspellingen uit eerdere prestaties, los van de UI zodat ze apart getest kunnen worden.
class PerformanceModel {
public:
    // Het Critical Speed-model is opgesteld voor inspanningen tot ongeveer een uur. Records die langer duren,
    // tellen niet mee in de fit, en een voorspelling die langer duurt wordt met Riegel gemaakt.
    static constexpr double kMaxModelDurationSec = 3600.0;

    // Zet het afstandslabel van een persoonlijk record om naar kilometers: "5 km", "Halve marathon", "Marathon" of
    // een eigen "12,5 km". Geeft 0 terug als het label niet herkend wordt.
    static double distanceKmFromLabel(const QString& label);

    // Voorspelt je tijd op targetDistanceKm uit al je records. Met minstens twee records van hoogstens een uur
    // (met verschillende tijden) en een voorspelling van hoogstens een uur gebruikt ze het Critical Speed-model;
    // anders Riegel, vertrekkend van het record met de afstand het dichtst bij het doel.
    // Gooit std::invalid_argument als er geen enkel geldig record is of de doelafstand 0 of minder is.
    static RacePrediction predictFromRecords(const std::vector<PerformanceRecord>& records, double targetDistanceKm);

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
