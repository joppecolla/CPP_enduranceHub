# Endurance Hub

Desktop app (C++17 / Qt 6) for runners: training zones, readiness and a check whether two
workouts (e.g. intervals + long run) can follow each other, based on workout content and recovery data.

## Build manual

Requirements (Windows or Linux):
- Qt 6.x with a matching compiler kit (e.g. "MinGW 64-bit"), installed via the Qt Online Installer
- CMake 3.16 or newer (included in the Qt installer under *Tools*)
- Git

### With Qt Creator
1. `git clone <URL of this repository>`
2. Qt Creator: *File > Open File or Project...* and select `CMakeLists.txt`
3. Select a Qt 6 kit and click *Configure Project*
4. `Ctrl+B` to build, `Ctrl+R` to run

### Command line
```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to your Qt, e.g. C:/Qt/6.11.2/mingw_64>
cmake --build build
ctest --test-dir build        # unit tests
```
To build only the core library and the tests (no Qt needed): add `-DBUILD_GUI=OFF`.

## UML diagram

Solid lines: implemented. Classes marked *planned* are part of the full project but not built yet.

```mermaid
classDiagram
    class Workout {
        <<abstract>>
        -string title_
        -vector~WorkoutStep~ steps_
        +addStep(step)
        +totalMinutes() double
        +hardMinutes() double
        +baseLoad() double
        +calculateLoad()* double
        +recoveryHours()* double
        +typeName()* string
    }
    class IntervalWorkout
    class LsdWorkout
    class WorkoutStep {
        -StepType type_
        -double durationMin_
        -uint8 zone_
        -uint8 repetitions_
        +load() double
        +isHard() bool
    }
    class ReadinessEngine {
        +readinessScore(snapshot) double
        +totalLoad(workouts) double
        +evaluateDoubleSession(first, second, gap, snapshot) DoubleSessionAdvice
    }
    class RecoverySnapshot
    class DoubleSessionAdvice
    class ZoneCalculator {
        -double thresholdPaceSecPerKm_
        +setThresholdPace(sec)
        +zones() vector~Zone~
    }
    class Zone
    class MainWindow
    class TodayTab
    class ZonesTab

    Workout <|-- IntervalWorkout
    Workout <|-- LsdWorkout
    Workout *-- WorkoutStep : composition
    ReadinessEngine ..> Workout : uses
    ReadinessEngine ..> RecoverySnapshot
    ReadinessEngine ..> DoubleSessionAdvice
    ZoneCalculator ..> Zone
    MainWindow *-- TodayTab
    MainWindow *-- ZonesTab
    TodayTab ..> ReadinessEngine
    ZonesTab *-- ZoneCalculator

    %% Planned
    class Activity {
        <<abstract>>
    }
    class RunningActivity
    class CyclingActivity
    class Shoe
    class PersonalRecord
    class RaceSimulator
    class RouteMatcher
    class StravaClient
    class WeatherClient
    class DataRepository
    class IHardwareLink {
        <<interface>>
    }
    class SerialHardwareLink
    class SimulatedHardwareLink
    class JournalEntry
    class TripGoal

    Activity <|-- RunningActivity
    Activity <|-- CyclingActivity
    IHardwareLink <|.. SerialHardwareLink
    IHardwareLink <|.. SimulatedHardwareLink
    RunningActivity --> Shoe
    RouteMatcher ..> Activity
    StravaClient ..> Activity : imports
    RaceSimulator ..> ZoneCalculator

    style Activity stroke-dasharray:5,5
    style RunningActivity stroke-dasharray:5,5
    style CyclingActivity stroke-dasharray:5,5
    style Shoe stroke-dasharray:5,5
    style PersonalRecord stroke-dasharray:5,5
    style RaceSimulator stroke-dasharray:5,5
    style RouteMatcher stroke-dasharray:5,5
    style StravaClient stroke-dasharray:5,5
    style WeatherClient stroke-dasharray:5,5
    style DataRepository stroke-dasharray:5,5
    style IHardwareLink stroke-dasharray:5,5
    style SerialHardwareLink stroke-dasharray:5,5
    style SimulatedHardwareLink stroke-dasharray:5,5
    style JournalEntry stroke-dasharray:5,5
    style TripGoal stroke-dasharray:5,5
```
