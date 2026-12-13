#include "engines/ReadinessEngine.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace endurancehub {

double ReadinessEngine::readinessScore(const RecoverySnapshot& s) const {
    const int sorenessClamped = std::clamp<int>(s.soreness, 1, 5);
    const double legs = 100.0 - (sorenessClamped - 1) * 25.0;
    return 0.5 * s.bodyBattery + 0.3 * s.sleepScore + 0.2 * legs;
}

// Vereiste 5: useful and correct polymorphism (explain why)
// De lijst bevat IntervalWorkout en LsdWorkout door elkaar, opgeslagen als unique_ptr<Workout>.
// Door polymorfisme kunnen we hieronder vlot over alle trainingen lopen en w->calculateLoad() oproepen:
// tijdens runtime wordt automatisch de formule van het juiste type gebruikt, zonder
// if/else op het type. Daarom werkt een nieuw trainingstype zonder deze lus te wijzigen.
// Gebruikt in TodayTab::onEvaluateBackToBack(): de sessie van vandaag + de geplande workout samen.
//
// Vereiste 27: useful proven (dynamic) polymorphism
// Bewezen doordat de uitkomst per type verschilt bij exact dezelfde oproep w->calculateLoad(): een
// IntervalWorkout geeft baseLoad() * 1.15, een LsdWorkout laat de belasting stijgen na 90 minuten. Welke
// versie loopt, wordt pas tijdens het uitvoeren bepaald via de virtuele tabel van het object waar de
// pointer naar wijst (dynamic binding), niet door het type Workout waarmee de lus werkt.
double ReadinessEngine::totalLoad(const std::vector<std::unique_ptr<Workout>>& workouts) const {
    double sum = 0.0;
    for (const std::unique_ptr<Workout>& w : workouts) {

        // Vereiste 46: useful usage of nullptr
        // Een lege unique_ptr in de lijst zou bij w->calculateLoad() crashen; die slaan we over.
        if (w == nullptr) continue;  // lege plaatsen negeren in plaats van crashen
        sum += w->calculateLoad();
    }
    return sum;
}

DoubleSessionAdvice ReadinessEngine::evaluateDoubleSession(const Workout& first, const Workout& second,
                                                           double gapHours, const RecoverySnapshot& snapshot) const {
    if (gapHours < 0.0) throw std::invalid_argument("gapHours must be >= 0");

    // Eigen schatting, geen gevalideerd model
    const double readiness = readinessScore(snapshot);
    // Fresh body (100) recovers 20% faster, exhausted body (0) 40% slower.
    const double readinessFactor = 1.4 - 0.6 * (readiness / 100.0);
    // A hard or very long second session demands more recovery than an easy one.
    double secondFactor = 0.7;
    if (second.isHard()) secondFactor = 1.2;
    else if (second.totalMinutes() > 90.0) secondFactor = 0.9;

    DoubleSessionAdvice advice;
    advice.availableHours = gapHours;
    advice.neededHours = first.recoveryHours() * readinessFactor * secondFactor;

    if (gapHours >= advice.neededHours) advice.verdict = Verdict::Good;
    else if (gapHours >= 0.75 * advice.neededHours) advice.verdict = Verdict::Caution;
    else advice.verdict = Verdict::NotAdvised;

    // Vereiste 44: useful string class usage (c++ functionality)
    // Met een ostringstream bouwen we de adviestekst op uit type, titel, uren en score,
    // en bewaren die als std::string in advice.reason om in de Start-tab te tonen.
    std::ostringstream out;
    out.precision(0);
    out << std::fixed << first.typeName() << " (" << first.title() << ") vraagt ongeveer "
        << advice.neededHours << " u herstel voor " << second.typeName() << " (" << second.title()
        << "); je hebt " << gapHours << " u. Herstelscore " << readiness << "/100.";
    advice.reason = out.str();
    return advice;
}

} // namespace endurancehub
