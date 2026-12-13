#ifndef ENDURANCEHUB_WORKOUTPLAN_H
#define ENDURANCEHUB_WORKOUTPLAN_H

#include <QDate>
#include <QString>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "engines/ZoneCalculator.h"
#include "models/Workout.h"

namespace endurancehub {

enum class StepKind : std::uint8_t { Warmup, Run, Recovery, Rest, Cooldown };
enum class DurationKind : std::uint8_t { LapButton, Time, Distance };
enum class TargetKind : std::uint8_t { None, HeartRateZone, PaceZone };

// Eén stap zoals je hem in de workout-bouwer ingeeft (bv. "Hardlopen 1 km in tempozone 4").
struct PlanStep {
    StepKind kind = StepKind::Run;
    DurationKind durationKind = DurationKind::Time;
    double durationValue = 5.0; // minuten bij Time, km bij Distance, genegeerd bij LapButton
    TargetKind targetKind = TargetKind::None;
    int targetZone = 2;         // 1..5
    QString notes;
};

// Een blok is ofwel één losse stap, ofwel een herhaling van meerdere stappen
// (bv. "Herhaal 4x: Hardlopen 1 km + Herstel 2 min").
struct PlanBlock {
    bool isRepeat = false;
    int repeatCount = 1;
    std::vector<PlanStep> steps;
};

// Een workout zoals de gebruiker hem bouwt en bewaart: naam, datum, notities en blokken.
// toWorkout() zet hem om naar een IntervalWorkout of LsdWorkout voor de ReadinessEngine.
class WorkoutPlan {
public:
    WorkoutPlan();
    WorkoutPlan(QString name, QDate date);

    // Vereiste 32: useful getters and setters for member variables
    // name_, date_ en notes_ zijn private. De getters geven een const referentie terug (geen kopie, geen
    // wijziging van buitenaf). Wijzigen kan enkel via de setters, en setName() verwijdert daarbij spaties
    // vooraan en achteraan, zodat " Tempo " en "Tempo" niet als twee verschillende namen in de lijst en in
    // data/workouts.txt terechtkomen. Met een publiek veld zou die opschoning omzeild kunnen worden.
    const QString& name() const { return name_; }
    void setName(const QString& name) { name_ = name.trimmed(); }
    const QDate& date() const { return date_; }
    void setDate(const QDate& date) { date_ = date; }
    const QString& notes() const { return notes_; }
    void setNotes(const QString& notes) { notes_ = notes; }

    // "10/12 Tempoduurloop": zo herken je de workout in lijsten en keuzemenu's.
    QString displayName() const;

    const std::vector<PlanBlock>& blocks() const { return blocks_; }
    PlanBlock& blockAt(std::size_t index);
    void addBlock(const PlanBlock& block) { blocks_.push_back(block); }
    void insertBlock(std::size_t index, const PlanBlock& block);
    void removeBlock(std::size_t index);
    void setBlocks(const std::vector<PlanBlock>& blocks) { blocks_ = blocks; }

    int stepCount() const;
    double estimatedMinutes(const ZoneCalculator& zones) const;
    bool hasHardSteps() const;

    // IntervalWorkout als er een harde stap (zone 4-5) in zit, anders LsdWorkout.
    std::unique_ptr<Workout> toWorkout(const ZoneCalculator& zones) const;

    // Hulpfuncties voor de UI en de omrekening
    static QString kindLabel(StepKind kind);
    static int effectiveZone(const PlanStep& step);
    static double stepMinutes(const PlanStep& step, const ZoneCalculator& zones);
    static PlanBlock makeStep(StepKind kind);
    static PlanBlock makeRepeat();

    // Vereiste 35: useful friend function or class
    // operator== is geen lid van WorkoutPlan maar een friend: ze mag de private velden name_, date_,
    // notes_ en blocks_ rechtstreeks vergelijken, zonder dat daar extra getters voor nodig zijn.
    // WorkoutBuilderTab::saveWorkout() gebruikt ze om te zien of een bewerkte workout echt verschilt van
    // de opgeslagen versie; zo wordt data/workouts.txt niet herschreven als er niets veranderd is.
    friend bool operator==(const WorkoutPlan& a, const WorkoutPlan& b);

private:
    QString name_;
    QDate date_;
    QString notes_;
    std::vector<PlanBlock> blocks_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTPLAN_H
