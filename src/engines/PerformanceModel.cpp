#include "engines/PerformanceModel.h"

#include <Eigen/Dense>
#include <cmath>
#include <stdexcept>

namespace endurancehub {

// Vereiste 58: useful (non trivial) usage of an external library (not Qt)
// Eigen (versie 3.4.0, third_party/eigen, licentie MPL 2.0) lost hier de gewogen kleinste-kwadratenfit op
// waaruit het Critical Speed-model volgt: afstand = kritische snelheid * tijd + D'. Elk record wordt een rij in
// een matrix A (tijd en een 1) met rechterlid b (afstand in m); rijen worden met sqrt(gewicht) geschaald, zodat
// een zwaarder record meer invloed heeft. Waarom Eigen en geen eigen formule voor een rechte lijn:
//  - een algemene oplossing voor elk aantal records en gewichten (geen vaste formule voor twee punten);
//  - een QR-ontbinding met kolomwisseling (ColPivHouseholderQR), numeriek stabieler dan de normaalvergelijking
//    (A^T A)^-1 A^T b, die bij tijden van duizenden seconden veel nauwkeurigheid verliest;
//  - qr.rank() meldt wanneer de records geen lijn bepalen (bv. dezelfde tijd twee keer), zodat we een duidelijke
//    fout geven in plaats van een onzinuitkomst;
//  - de residuen (A*x - b) geven rechtstreeks de kwaliteit van de fit (R^2), die in de app getoond wordt.
// Bron van het model: Monod & Scherrer (1965), toegepast op hardlopen; het blijft een model: het klopt het best
// voor wedstrijden van ongeveer 3 tot 30 minuten en voor records die recent en op vergelijkbare ondergrond zijn.
// Getest in tests/test_performancemodel.cpp.
CriticalSpeedFit PerformanceModel::fitCriticalSpeed(const std::vector<PerformanceRecord>& records) {
    if (records.size() < 2) {
        throw std::invalid_argument("fitCriticalSpeed: minstens twee records nodig");
    }
    for (const PerformanceRecord& record : records) {
        if (record.distanceKm <= 0.0 || record.timeSec <= 0.0 || record.weight <= 0.0) {
            throw std::invalid_argument("fitCriticalSpeed: afstand, tijd en gewicht moeten groter dan 0 zijn");
        }
    }

    const Eigen::Index n = static_cast<Eigen::Index>(records.size());
    Eigen::MatrixXd A(n, 2);
    Eigen::VectorXd b(n);
    Eigen::VectorXd weights(n);
    Eigen::VectorXd distances(n);
    for (Eigen::Index i = 0; i < n; ++i) {
        const PerformanceRecord& record = records[static_cast<std::size_t>(i)];
        const double rootWeight = std::sqrt(record.weight);
        const double distanceM = record.distanceKm * 1000.0;
        A(i, 0) = rootWeight * record.timeSec;
        A(i, 1) = rootWeight;
        b(i) = rootWeight * distanceM;
        weights(i) = record.weight;
        distances(i) = distanceM;
    }

    const Eigen::ColPivHouseholderQR<Eigen::MatrixXd> qr(A);
    if (qr.rank() < 2) {
        throw std::invalid_argument("fitCriticalSpeed: de records bepalen geen lijn (zelfde tijd of afstand)");
    }
    const Eigen::VectorXd solution = qr.solve(b);

    CriticalSpeedFit fit;
    fit.criticalSpeedMs = solution(0);
    fit.anaerobicDistanceM = solution(1);
    fit.recordCount = static_cast<int>(n);
    if (fit.criticalSpeedMs <= 0.0) {
        throw std::invalid_argument("fitCriticalSpeed: de records geven geen positieve snelheid");
    }

    // R^2 = 1 - (gewogen som van kwadraten van de residuen) / (gewogen totale variatie van de afstanden)
    const double residual = (A * solution - b).squaredNorm();
    const double weightSum = weights.sum();
    const double meanDistance = (weights.array() * distances.array()).sum() / weightSum;
    const double total = (weights.array() * (distances.array() - meanDistance).square()).sum();
    fit.rSquared = total > 0.0 ? 1.0 - residual / total : 1.0;
    return fit;
}

double PerformanceModel::predictTimeSec(const CriticalSpeedFit& fit, double distanceKm) {
    const double distanceM = distanceKm * 1000.0;
    if (fit.criticalSpeedMs <= 0.0 || distanceM <= fit.anaerobicDistanceM) {
        throw std::invalid_argument("predictTimeSec: de afstand moet groter zijn dan D' en de snelheid positief");
    }
    return (distanceM - fit.anaerobicDistanceM) / fit.criticalSpeedMs;
}

} // namespace endurancehub
