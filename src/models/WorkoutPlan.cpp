#include "models/WorkoutPlan.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"

namespace endurancehub {

namespace {
// Een stap "tot je op Lap drukt" heeft geen vaste duur; we schatten hem voor de belasting.
constexpr double kLapWarmupCooldownMinutes = 10.0;
constexpr double kLapOtherMinutes = 5.0;

StepType toStepType(const PlanStep& step) {
    switch (step.kind) {
        case StepKind::Warmup: return StepType::Warmup;
        case StepKind::Cooldown: return StepType::Cooldown;
        case StepKind::Recovery:
        case StepKind::Rest: return StepType::Recovery;
        case StepKind::Run:
        default: return WorkoutPlan::effectiveZone(step) >= 4 ? StepType::Work : StepType::Steady;
    }
}
} // namespace

WorkoutPlan::WorkoutPlan() : WorkoutPlan(QString(), QDate::currentDate()) {}

WorkoutPlan::WorkoutPlan(QString name, QDate date) : name_(std::move(name)), date_(date) {}

QString WorkoutPlan::displayName() const {
    return QString("%1 %2").arg(date_.toString("dd/MM"), name_);
}

PlanBlock& WorkoutPlan::blockAt(std::size_t index) {
    if (index >= blocks_.size()) throw std::out_of_range("WorkoutPlan::blockAt: index buiten bereik");
    return blocks_[index];
}

void WorkoutPlan::insertBlock(std::size_t index, const PlanBlock& block) {
    const std::size_t safeIndex = std::min(index, blocks_.size());
    blocks_.insert(blocks_.begin() + static_cast<std::ptrdiff_t>(safeIndex), block);
}

void WorkoutPlan::removeBlock(std::size_t index) {
    if (index < blocks_.size()) blocks_.erase(blocks_.begin() + static_cast<std::ptrdiff_t>(index));
}

int WorkoutPlan::stepCount() const {
    int count = 0;
    for (const PlanBlock& block : blocks_) count += static_cast<int>(block.steps.size());
    return count;
}

double WorkoutPlan::estimatedMinutes(const ZoneCalculator& zones) const {
    double total = 0.0;
    for (const PlanBlock& block : blocks_) {
        double blockMinutes = 0.0;
        for (const PlanStep& step : block.steps) blockMinutes += stepMinutes(step, zones);
        total += blockMinutes * (block.isRepeat ? block.repeatCount : 1);
    }
    return total;
}

bool WorkoutPlan::hasHardSteps() const {
    for (const PlanBlock& block : blocks_) {
        for (const PlanStep& step : block.steps) {
            if (toStepType(step) == StepType::Work) return true;
        }
    }
    return false;
}

std::unique_ptr<Workout> WorkoutPlan::toWorkout(const ZoneCalculator& zones) const {
    std::unique_ptr<Workout> workout;
    if (hasHardSteps()) workout = std::make_unique<IntervalWorkout>(displayName().toStdString());
    else workout = std::make_unique<LsdWorkout>(displayName().toStdString());

    for (const PlanBlock& block : blocks_) {
        const int reps = std::clamp(block.isRepeat ? block.repeatCount : 1, 1, 255);
        for (const PlanStep& step : block.steps) {
            workout->addStep(WorkoutStep(toStepType(step), stepMinutes(step, zones),
                                         static_cast<std::uint8_t>(effectiveZone(step)),
                                         static_cast<std::uint8_t>(reps)));
        }
    }
    return workout;
}

QString WorkoutPlan::kindLabel(StepKind kind) {
    switch (kind) {
        case StepKind::Warmup: return "Warm-up";
        case StepKind::Recovery: return "Herstel";
        case StepKind::Rest: return "Rust";
        case StepKind::Cooldown: return "Cooldown";
        case StepKind::Run:
        default: return "Hardlopen";
    }
}

int WorkoutPlan::effectiveZone(const PlanStep& step) {
    if (step.targetKind != TargetKind::None) return std::clamp(step.targetZone, 1, 5);
    // Zonder doel: rustig voor alles behalve een gewone hardloopstap.
    return step.kind == StepKind::Run ? 2 : 1;
}

double WorkoutPlan::stepMinutes(const PlanStep& step, const ZoneCalculator& zones) {
    switch (step.durationKind) {
        case DurationKind::Time:
            return std::max(0.0, step.durationValue);
        case DurationKind::Distance: {
            // Afstand -> tijd via het midden van de tempozone (op basis van je drempeltempo).
            const std::vector<Zone> all = zones.zones();
            const Zone& zone = all.at(static_cast<std::size_t>(effectiveZone(step) - 1));
            const double secPerKm = (zone.fastestSecPerKm + zone.slowestSecPerKm) / 2.0;
            return std::max(0.0, step.durationValue) * secPerKm / 60.0;
        }
        case DurationKind::LapButton:
        default:
            return (step.kind == StepKind::Warmup || step.kind == StepKind::Cooldown)
                       ? kLapWarmupCooldownMinutes
                       : kLapOtherMinutes;
    }
}

PlanBlock WorkoutPlan::makeStep(StepKind kind) {
    PlanStep step;
    step.kind = kind;
    if (kind == StepKind::Warmup || kind == StepKind::Cooldown) {
        step.durationKind = DurationKind::LapButton;
    } else {
        step.durationKind = DurationKind::Distance;
        step.durationValue = 1.0;
    }
    PlanBlock block;
    block.steps.push_back(step);
    return block;
}

PlanBlock WorkoutPlan::makeRepeat() {
    PlanStep run;
    run.kind = StepKind::Run;
    run.durationKind = DurationKind::Distance;
    run.durationValue = 1.0;
    run.targetKind = TargetKind::PaceZone;
    run.targetZone = 4;

    PlanStep recovery;
    recovery.kind = StepKind::Recovery;
    recovery.durationKind = DurationKind::Time;
    recovery.durationValue = 2.0;

    PlanBlock block;
    block.isRepeat = true;
    block.repeatCount = 4;
    block.steps = {run, recovery};
    return block;
}

} // namespace endurancehub
