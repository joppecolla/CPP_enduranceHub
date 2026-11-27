#ifndef ENDURANCEHUB_WORKOUTSTEP_H
#define ENDURANCEHUB_WORKOUTSTEP_H

#include <cstdint>

namespace endurancehub {

enum class StepType : std::uint8_t { Warmup, Work, Recovery, Cooldown, Steady };

// One building block of a workout, e.g. "6 x 4 min in zone 4".
class WorkoutStep {
public:
    WorkoutStep();
    WorkoutStep(StepType type, double durationMin, std::uint8_t zone, std::uint8_t repetitions = 1);
    WorkoutStep(StepType type, double durationMin);

    // Inline getters: trivial one-liners, called very often from the engine.
    StepType type() const { return type_; }
    double durationMin() const { return durationMin_; }
    std::uint8_t zone() const { return zone_; }
    std::uint8_t repetitions() const { return repetitions_; }

    double totalMinutes() const;
    double load() const;
    bool isHard() const;

    static std::uint8_t defaultZoneFor(StepType type);

private:
    StepType type_;
    double durationMin_;
    std::uint8_t zone_;        // 1..5
    std::uint8_t repetitions_; // 1..255
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTSTEP_H
