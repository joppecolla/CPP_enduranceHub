# Endurance Hub

Desktop app (C++17 / Qt 6) for runners: training zones, readiness and a check whether two
workouts (e.g. intervals + long run) can follow each other, based on workout content and recovery data.

## Build manual
Vereiste 20: working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)

Requirements (Windows, tested with Qt 6.11.2 and MinGW 13.1):
- Qt 6.x with the "MinGW 64-bit" kit, installed via the Qt Online Installer. Also tick *Qt Creator*, *CMake* and *Ninja* under *Tools*. The OpenGL widgets used for the 3D weather surface are part of the standard Qt install, nothing extra is needed
- Git
- Optional: the Qt module *Qt Serial Port*, only needed for the PSoC board (see [PSoC board](#psoc-board-optional)). Without it the app builds and runs normally, just without the board connection

### With Qt Creator (recommended)
1. `git clone https://github.com/joppecolla/CPP_enduranceHub.git`
2. Qt Creator: *File > Open File or Project...* and select `CMakeLists.txt`
3. Select a Qt 6 kit and click *Configure Project*
4. `Ctrl+B` to build, `Ctrl+R` to run

### Command line
Make sure `cmake`, `ninja` and the MinGW compiler are on your `PATH` (with the Qt installer they are in `C:\Qt\Tools\CMake_64\bin`, `C:\Qt\Tools\Ninja` and `C:\Qt\Tools\mingw1310_64\bin`).
```
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=<path to your Qt, e.g. C:/Qt/6.11.2/mingw_64>
cmake --build build
ctest --test-dir build --output-on-failure    # runs the unit tests
```
To start the program from a terminal, add the Qt `bin` folder (e.g. `C:\Qt\6.11.2\mingw_64\bin`) to your `PATH` first, then run `build\EnduranceHub.exe`. Keep the `build` folder inside the project folder: the app looks for the `data/` folder of the project by walking up from the program's location.

### Demo mode (no account or API key needed)
The author's own training data is not in git. On a fresh clone the app therefore starts in **demo mode** by itself:
a yellow banner *DEMO-DATA* shows at the top of the window, and the app uses made-up data from `data/demo/`.
That folder is created again at every start, with dates relative to today, so the weekly sleep chart is never empty.

What the demo contains: 14 days of sleep, HRV and Body Battery, 8 runs with neutral titles, 4 routes, a sleep history for
the weekly chart and 4 personal records (5 km, 10 km, half marathon, marathon), so the card *Voorspel uit je records* in the
race simulator works too. Changes you make in demo mode are lost at the next start; `data/demo/` is in `.gitignore`.

- **Force demo mode** even when you have your own data: start the program with `--demo` (in Qt Creator: *Projects > Run > Command line arguments*)
- **Use your own data:** fill in your own Intervals.icu key (see below) and synchronize. A real sync or GPX import always writes to `data/`, never to `data/demo/`, so made-up data never ends up in your own files. Restart the app to leave demo mode (the banner stays until then)
- **Keep your data somewhere else:** set the environment variable `ENDURANCEHUB_DATA_DIR` to a folder
- The files with personal data (`data/synced_*.txt`, `data/gear_pr_data.txt`, `data/sleep_history.csv`) are in `.gitignore`. Older commits in the history still contain the author's training data from before demo mode existed

The choice of folder is the class `DataLocation`, the made-up data comes from `DemoDataGenerator`. Both are covered by unit tests
(`tests/test_datalocation.cpp`, `tests/test_demodata.cpp`, part of `ctest`).

## Features and extras

### Intervals.icu sync (optional)
The tab *Hardware & Sync* connects to the [Intervals.icu](https://intervals.icu) REST API, which collects the data of a sports
watch such as Garmin. One click on *Synchroniseren* fetches, for the chosen number of days:
- the **activities** (`/activities`: title, date, sport, distance, moving time, elevation gain, average heart rate), from which the **routes** are derived
- the **wellness data** (`/wellness`: sleep score, sleep duration, resting heart rate, HRV and Body Battery), which feeds the readiness score and the weekly sleep chart on the *Start* tab

Technically: an HTTP GET with Basic authentication (user `API_KEY`, your key as password) on a worker thread with its own event loop, so the window stays responsive.
The progress bar shows the steps and the sync can be cancelled. GPX files can also be imported without an account.
The JSON answers are converted by the class `IntervalsParser`, which knows nothing about the network or the window.

**A real sync needs your own account and API key**, which is why the author's key is not shared. Your key is never stored in git
(`data/intervals_config.txt` is in `.gitignore`). To use the sync, either enter your athlete ID and API key in the tab and click save, or copy
`data/intervals_config.example.txt` to `data/intervals_config.txt` and fill in your own values. The app works without it (demo mode).

**Checking the sync without a key:** `tests/test_intervalsparser.cpp` (part of `ctest`) runs fixed, made-up Intervals.icu answers through the
parser: the fields of activities and wellness days, the fall-backs (`hrvSDNN`, `BodyBattery`, missing name or type), rounding, days without data and
invalid answers (no JSON, an error message). The network request itself can only be tested with a real key, which the author did with their own account.

### PSoC board (optional)
The app can talk to a **PSoC 6 WiFi-BT Pioneer Kit (CY8CKIT-062-WiFi-BT)** over UART (through the USB cable). The board shows
the readiness score of the *Start* tab on its RGB LED: red below 55, orange from 55 to 77, green from 78 (the same
thresholds as the label of the readiness gauge). The board also reports a press of its button (SW2) back to the app.
The messages are plain text lines (`READY:<score>`, answered with `ACK:<score>`, and `BTN`); the full protocol is in
`firmware/psoc/EnduranceHub_PSoC/README.md`.

**What you need to build the app with the board connection:** the Qt module *Qt Serial Port*. Without it CMake prints
"Qt Serial Port niet gevonden" and the app is built without the board connection; the card on the *Hardware & Sync* tab
then says so. To install it:
1. Close Qt Creator and start `C:\Qt\MaintenanceTool.exe` (sign in with your Qt account)
2. *Add or remove components*, then type `serial` in the search box (set *Show* to include all releases if nothing appears)
3. Tick *Qt Serial Port* under your Qt version (e.g. Qt 6.11.2), click *Next* and *Update*
4. In Qt Creator run *Build > Run CMake* again. The output should now contain "Qt Serial Port gevonden"

No terminal program is needed: the app has its own card for the board. A terminal program (e.g. Tera Term or PuTTY, 115200 baud)
is only useful to test the firmware without the app.

**Firmware:** the ModusToolbox project is in `firmware/psoc/EnduranceHub_PSoC/` (build and flash instructions in the README there).

**Try it:**
1. Connect the board with the USB cable. In Windows Device Manager it shows up as *KitProg3 USB-UART* with a COM port (e.g. COM5)
2. Close every other program that uses that COM port (a terminal program or the ModusToolbox serial monitor), because only one program can use it at a time
3. Start the app, open *Hardware & Sync*, pick the COM port in the card *PSoC-bord* and click *Verbinden*
4. Click *Stuur testscore* with 30, 60 and 90: the LED turns red, orange and green and the card shows "Bord bevestigde score ..."
5. Press SW2 on the board: the card shows "Knop op het bord ingedrukt"
6. Change something on the *Start* tab: the new readiness score is sent to the board automatically

The protocol and the handling of incoming data are covered by unit tests that run without a board
(`tests/test_psocprotocol.cpp` and `tests/test_psoclink.cpp`, part of `ctest`). The connection with the real board is tested by hand as described above.

### External library: Eigen

The app uses [Eigen](https://eigen.tuxfamily.org) 3.4.0, a C++ linear algebra library. It is header-only and a copy
is included in the repository (`third_party/eigen/`, only the `Eigen/` headers and the licence files, unchanged), so
nothing has to be installed and the build works from scratch. CMake adds the folder as an include directory.
Eigen is mostly licensed under MPL 2.0 (see `third_party/eigen/COPYING.MPL2` and `COPYING.README`).

What it does in the app: `PerformanceModel` (`src/engines/PerformanceModel.cpp`) fits the Critical Speed model
`distance = critical speed * time + D'` through your personal records with a weighted least-squares fit. Eigen's
`ColPivHouseholderQR` solves it for any number of records, is more numerically stable than the normal equations,
and its rank check detects records that do not define a line (for example the same time twice). The residuals
give the R² that the app shows. The result is used in the *Race simulator* tab, in the card *Voorspel uit je records*:
with two or more records of at most one hour it uses Critical Speed, otherwise it falls back on the Riegel formula.
It is a model, not a guarantee: it is most reliable for efforts of roughly 3 to 30 minutes and recent records.

The fit and the choice of model are covered by `tests/test_performancemodel.cpp` (part of `ctest`), with expected
values calculated by hand before the code existed.

### 3D weather surface (OpenGL)

The *Race simulator* tab has a card *3D-weeroppervlak: temperatuur en wind*. It draws a 3D surface with OpenGL: the two
horizontal axes are the temperature (-5 to 40 °C) and the head-wind speed (0 to 40 km/h), the height is your expected
finish time for the current distance, pace and elevation. You see in one picture how heat and wind add up and where
your current setting lies (the dark marker, with your finish time on that spot). A legend in the corner names the axes and
the fastest and slowest time. Drag to rotate, scroll to zoom, double-click to reset. The coloured edges on the
floor show the axes (orange = temperature, purple = wind). The surface always assumes wind from the front, otherwise the wind axis would do nothing;
the flat part at high wind is the 25% cap of the wind model in `RaceSimulatorEngine`.

The numbers come from the class `WeatherSurface` (`src/engines/WeatherSurface.cpp`): it calls `RaceSimulatorEngine::simulate`
for every grid point and builds the vertices, triangles, marker position and colours without any OpenGL. That part is covered by
`tests/test_weathersurface.cpp` (part of `ctest`), written before the code. The drawing itself is `SurfaceWidget3D`
(`src/ui/surfacewidget3d.cpp`, a `QOpenGLWidget` with its own shaders, buffers, perspective camera and depth buffer); it was checked by eye.

## Solved bug tickets
Vereiste 54: solve bug ticket (with pull request or commit message issue link and issue branch)

| Issue | Problem | Fix |
|---|---|---|
| #2 | *Sla workout op bewaart niets: na herstart is de workout weg.* Workouts only lived in memory (`std::vector<WorkoutPlan>` in `WorkoutBuilderTab`). | New class `WorkoutStorage` saves all workouts to `data/workouts.txt` after saving, duplicating or deleting, and loads them when the app starts. Branch `fix/issue-2-workouts-opslaan`, merged via a pull request. |
| #4 | *Gereedheidsmeter op Start blijft altijd op 70 staan.* `TodayTab` used `setProperty("value", ...)`, but `ReadinessGauge` has no such property, so the gauge kept its default score. | Call `setScore()` directly, which also updates the status label. |
| #6 | *Slaapscore van gisteren wordt als slaapscore van vandaag getoond en opgeslagen.* Without a sync today, `TodayTab` took the newest synced entry with sleep data (yesterday's) without checking its date, showed it as today's sleep and saved it as today's entry in `sleep_history.csv`. The morning check-in then no longer appeared. | New function `HardwareSyncStorage::findSleepForDay()` only accepts an entry dated today, and `TodayTab` uses it, so yesterday's sleep is no longer shown or saved as today's and the morning check-in appears when there is no sleep data yet. Fixed test-first: `tests/test_wellness.cpp` was committed failing first, the fix in the next commit (`Fixes #6`). Branch `fix/issue-6-slaapscore-van-gisteren`, merged via a pull request. |

## Bug reported on another project
Vereiste 55: report a bug ticket on another project

I reported a bug in a fellow student's project, [FitnessQuest](https://github.com/TiesBerghs447/C-fitness-quest) (C++/Qt):
[issue #1: Streak is never updated: dashboard always shows 0 and streak achievements can't be unlocked](https://github.com/TiesBerghs447/C-fitness-quest/issues/1).
I built the project, saved a workout and saw the streak stay at 0 on the dashboard and on the achievements page. In the code,
`User::setStreak()` is only called when loading `users.json` and in the unit tests, never after a workout is saved. The issue lists
the steps to reproduce, expected and actual behaviour, the likely cause and a suggested fix.

## UML diagram
Vereiste 1: UML diagram of the entire planned project

Full class structure of the project (all classes live in namespace `endurancehub`).

### Models & engines (logic, independent of the UI)

```mermaid
classDiagram
    direction TB

    class Workout {
        <<abstract>>
        -string title_
        -vector~WorkoutStep~ steps_
        +addStep(const WorkoutStep&)
        +totalMinutes() double
        +hardMinutes() double
        +baseLoad() double
        +isHard() bool
        +calculateLoad()* double
        +recoveryHours()* double
        +typeName()* string
    }
    class IntervalWorkout {
        +calculateLoad() double
        +recoveryHours() double
        +typeName() string
    }
    class LsdWorkout {
        +calculateLoad() double
        +recoveryHours() double
        +typeName() string
    }
    class WorkoutStep {
        -StepType type_
        -double durationMin_
        -uint8 zone_
        -uint8 repetitions_
        +totalMinutes() double
        +load() double
        +isHard() bool
    }
    class StepType {
        <<enumeration>>
        Warmup
        Work
        Recovery
        Cooldown
        Steady
    }
    class WorkoutLibrary {
        +presetNames()$ vector~string~
        +createPreset(int)$ unique_ptr~Workout~
        +fromSession(int, int)$ unique_ptr~Workout~
    }
    class ReadinessEngine {
        +readinessScore(snapshot) double
        +totalLoad(workouts) double
        +evaluateDoubleSession(first, second, gapHours, snapshot) DoubleSessionAdvice
    }
    class RecoverySnapshot {
        +uint8 bodyBattery
        +uint8 sleepScore
        +uint8 soreness
    }
    class DoubleSessionAdvice {
        +Verdict verdict
        +double neededHours
        +double availableHours
        +string reason
    }
    class ZoneCalculator {
        -double thresholdPaceSecPerKm_
        +setThresholdPace(double)
        +zones() vector~Zone~
        +formatPace(double)$ string
    }
    class Zone {
        +uint8 number
        +string name
        +double fastestSecPerKm
        +double slowestSecPerKm
    }
    class RaceSimulatorEngine {
        +simulate(input)$ RaceSimulationResult
        +formatPaceMinSec(double)$ QString
        +formatDurationHms(double)$ QString
        +predictTimeRiegel(distance, time, target)$ double
    }
    class PerformanceRecord {
        +double distanceKm
        +double timeSec
        +double weight
    }
    class CriticalSpeedFit {
        +double criticalSpeedMs
        +double anaerobicDistanceM
        +double rSquared
    }
    class RacePrediction {
        +double timeSec
        +PredictionModel model
        +CriticalSpeedFit fit
    }
    class PredictionModel {
        <<enumeration>>
        CriticalSpeed
        Riegel
    }
    class PerformanceModel {
        +fitCriticalSpeed(records)$ CriticalSpeedFit
        +predictTimeSec(fit, distanceKm)$ double
        +predictFromRecords(records, distanceKm)$ RacePrediction
        +distanceKmFromLabel(QString)$ double
    }
    class WeatherSurface {
        +compute(base, tempMin, tempMax, windMin, windMax, tempSteps, windSteps)$ WeatherSurfaceGrid
        +buildVertices(grid)$ vector~SurfaceVertex~
        +buildTriangleIndices(grid)$ vector~uint~
        +markerAt(grid, tempC, windKmh)$ SurfaceVertex
        +colorForHeight(t, r, g, b)$
    }
    class WeatherSurfaceGrid {
        +tempSteps int
        +windSteps int
        +seconds vector~double~
        +at(ti, wi) double
    }
    class SurfaceVertex {
        +x, y, z float
        +r, g, b float
    }
    class Eigen:::external {
        <<external>>
        ColPivHouseholderQR
    }
    class PsocProtocol {
        +formatReady(int)$ QByteArray
        +formatWorkout(name, minutes, ok)$ QByteArray
        +formatRecovery(sleep, hrv, bodyBattery)$ QByteArray
        +parseLine(QByteArray)$ Message
    }
    class PsocLink {
        -QSerialPort* port_
        +isSupported()$ bool
        +availablePorts()$ QStringList
        +open(portName) bool
        +close()
        +sendReadiness(int) slot
        +sendWorkout(name, minutes, ok) slot
        +sendRecovery(sleep, hrv, bodyBattery) slot
        +acknowledged(int) signal
        +buttonPressed() signal
        +logReceived(QString) signal
    }
    class RaceSimulationInput
    class RaceSimulationResult

    class Repository~T~ {
        -vector~T~ items_
        +add(const T&)
        +removeAt(size_t) bool
        +at(size_t) T&
        +all() vector~T~
    }
    class TrackableItem {
        <<abstract>>
        -QString name_
        -QString dateStr_
        +summaryLine()* QString
    }
    class RunningShoe {
        -double currentKm_
        -double maxKm_
        +wearPercentage() double
        +addKilometers(double)
        +summaryLine() QString
    }
    class PersonalRecord {
        -int totalSeconds_
        +formattedTime() QString
        +summaryLine() QString
    }
    class GearPrStorage {
        +saveToFile(path, shoes, prs)$
        +loadFromFile(path, shoes, prs)$
    }
    class GearPrException
    class TrainingWeekPlan {
        +weatherLoadIndex() double
        +adjustedPaceSecPerKm() int
        +weatherAdjustmentAdvice() QString
    }
    class BuildWeatherEngine {
        +summarize(weeks)$ BuildWeatherSummary
        +defaultSeedWeeks()$ vector~TrainingWeekPlan~
    }
    class BuildWeatherStorage {
        +saveToFile(path, weeks)$
        +loadFromFile(path)$ vector~TrainingWeekPlan~
    }
    class BuildWeatherSummary
    class BuildWeatherException
    class HardwareSyncStorage {
        +loadIntervalsConfig(path)$ IntervalsConfig
        +loadActivities(path)$ vector~SyncedActivity~
        +loadRoutes(path)$ vector~SyncedRoute~
        +loadWellness(path)$ vector~SyncedWellness~
        +realActivitiesFilePath()$ QString
        +realRoutesFilePath()$ QString
        +realWellnessFilePath()$ QString
        +usingDemoData()$ bool
    }
    class IntervalsConfig
    class SyncedActivity
    class SyncedRoute
    class SyncedWellness
    class SleepStorage {
        +hasTodayEntry(SleepEntry&)$ bool
        +saveTodayEntry(int, QString)$
        +last7Days()$ QList~SleepEntry~
    }
    class SleepEntry

    class DataLocationInfo {
        +QString dir
        +bool isDemo
    }
    class DataLocation {
        +resolve(projectRoot, overrideDir, forceDemo)$ DataLocationInfo
        +current()$ DataLocationInfo
        +realDataDir()$ QString
        +projectRoot()$ QDir
    }
    class DemoData {
        +vector~SyncedWellness~ wellness
        +vector~SyncedActivity~ activities
        +vector~SyncedRoute~ routes
        +vector~PersonalRecord~ records
    }
    class DemoDataGenerator {
        +generate(today)$ DemoData
        +writeFiles(dir, data)$
        +refreshIfDemo(today)$ bool
    }
    class IntervalsParser {
        +parseActivities(json, withRoutes, activities, routes)$ bool
        +parseWellness(json)$ vector~SyncedWellness~
        +mapRouteType(sportType)$ QString
    }

    class WorkoutPlan {
        -QString name_
        -QDate date_
        -vector~PlanBlock~ blocks_
        +displayName() QString
        +estimatedMinutes(const ZoneCalculator&) double
        +toWorkout(const ZoneCalculator&) unique_ptr~Workout~
    }
    class PlanBlock {
        +bool isRepeat
        +int repeatCount
        +vector~PlanStep~ steps
    }
    class PlanStep {
        +StepKind kind
        +DurationKind durationKind
        +double durationValue
        +TargetKind targetKind
        +int targetZone
    }

    class WorkoutStorage {
        -QString filePath_
        +load() vector~WorkoutPlan~
        +save(workouts)
        +defaultFilePath()$ QString
    }
    class WorkoutStorageException

    Workout <|-- IntervalWorkout
    Workout <|-- LsdWorkout
    Workout *-- WorkoutStep : composition
    WorkoutStep --> StepType
    WorkoutLibrary ..> IntervalWorkout : creates
    WorkoutLibrary ..> LsdWorkout : creates
    ReadinessEngine ..> Workout : uses (polymorphic)
    ReadinessEngine ..> RecoverySnapshot
    ReadinessEngine ..> DoubleSessionAdvice
    ZoneCalculator ..> Zone
    RaceSimulatorEngine ..> RaceSimulationInput
    RaceSimulatorEngine ..> RaceSimulationResult

    TrackableItem <|-- RunningShoe
    TrackableItem <|-- PersonalRecord
    Repository~T~ o-- TrackableItem : T = RunningShoe / PersonalRecord
    GearPrStorage ..> Repository~T~
    GearPrStorage ..> GearPrException : throws

    BuildWeatherEngine ..> TrainingWeekPlan
    BuildWeatherEngine ..> BuildWeatherSummary
    BuildWeatherStorage ..> TrainingWeekPlan
    BuildWeatherStorage ..> BuildWeatherException : throws

    HardwareSyncStorage ..> IntervalsConfig
    HardwareSyncStorage ..> SyncedActivity
    HardwareSyncStorage ..> SyncedRoute
    HardwareSyncStorage ..> SyncedWellness
    SleepStorage ..> SleepEntry

    DataLocation ..> DataLocationInfo : returns
    WorkoutStorage ..> DataLocation : data folder
    GearPrStorage ..> DataLocation : data folder
    BuildWeatherStorage ..> DataLocation : data folder
    HardwareSyncStorage ..> DataLocation : data folder
    SleepStorage ..> DataLocation : demo folder in demo mode
    DemoDataGenerator ..> DemoData : creates
    DemoDataGenerator ..> DataLocation : refreshIfDemo
    DemoDataGenerator ..> HardwareSyncStorage : writes synced_*.txt
    DemoDataGenerator ..> GearPrStorage : writes gear_pr_data.txt
    DemoData *-- SyncedWellness
    DemoData *-- SyncedActivity
    DemoData *-- SyncedRoute
    DemoData *-- PersonalRecord
    IntervalsParser ..> SyncedActivity : creates
    IntervalsParser ..> SyncedRoute : creates
    IntervalsParser ..> SyncedWellness : creates

    WorkoutPlan *-- PlanBlock : composition
    PlanBlock *-- PlanStep : composition
    WorkoutPlan ..> Workout : toWorkout()
    WorkoutPlan ..> ZoneCalculator : distance to time
    WorkoutStorage ..> WorkoutPlan : data/workouts.txt
    WorkoutStorage ..> WorkoutStorageException : throws

    PerformanceModel ..> PerformanceRecord : input
    PerformanceModel ..> CriticalSpeedFit : fit
    PerformanceModel ..> RacePrediction : result
    RacePrediction *-- CriticalSpeedFit
    RacePrediction --> PredictionModel
    PerformanceModel ..> Eigen : least-squares fit (QR)
    PerformanceModel ..> RaceSimulatorEngine : Riegel fallback
    PerformanceModel ..> PersonalRecord : records come from here (via the UI)
    WeatherSurface ..> RaceSimulatorEngine : simulate per grid point (head-wind)
    WeatherSurface ..> WeatherSurfaceGrid : result
    WeatherSurface ..> SurfaceVertex : vertices to draw
    PsocLink ..> PsocProtocol : formats and parses lines

    classDef external fill:#eef4ff,stroke:#5b7bd5,color:#1f3a8a
```

### UI (Qt widgets)

```mermaid
classDiagram
    direction TB

    class QMainWindow
    class QWidget
    class QFrame
    class QDialog

    class MainWindow {
        -QStackedWidget* stack_
        -vector~QPushButton*~ navButtons_
        -selectTab(int)
    }
    class TodayTab {
        -ReadinessEngine engine_
        -onEvaluateBackToBack()
        -onSyncWellnessFromIntervals()
        +readiness() int
        +readinessChanged(int) signal
    }
    class WorkoutBuilderTab {
        -WorkoutStorage storage_
        -vector~WorkoutPlan~ workouts_
        -WorkoutPlan draft_
        -ZoneCalculator zones_
        +setThresholdPace(double) slot
        -saveWorkout()
        -enterReorderMode()
    }
    class WorkoutProfileWidget {
        +setSegments(segments)
        +colorFor(StepKind)$ QColor
        #paintEvent(QPaintEvent*)
    }
    class ZonesTab {
        -ZoneCalculator calculator_
        +thresholdPaceChanged(double) signal
    }
    class RaceSimulatorTab {
        -predictFromRecords()
        -updateWeatherSurface(input)
    }
    class SurfaceWidget3D {
        -WeatherSurfaceGrid grid_
        +setSurface(grid, tempC, windKmh)
        #initializeGL()
        #paintGL()
        #mouse and wheel events
    }
    class GearPrTab {
        -Repository~RunningShoe~ shoes_
        -Repository~PersonalRecord~ prs_
    }
    class BuildWeatherTab {
        -vector~TrainingWeekPlan~ weeks_
    }
    class BuildWeatherChartWidget
    class RoutesJournalTab {
        -vector~SyncedRoute~ routes_
        -vector~JournalEntry~ journalEntries_
    }
    class JournalEntry
    class RouteMapWidget {
        -vector~GpxTrackPoint~ trackPoints_
        +loadGpxTrack(path)$
    }
    class HardwareSyncTab {
        -thread workerThread_
        -mutex stateMutex_
        -runIntervalsWorker(IntervalsConfig)
        -runGpxImportWorker(QStringList, bool)
        +psocLink() PsocLink*
    }
    class PsocPanel {
        -PsocLink* link_
        -refreshPorts()
        -onConnectClicked()
        -onSendTest()
    }
    class ReadinessGauge {
        -int score_
        +setScore(int)
        #paintEvent(QPaintEvent*)
    }
    class SlaapscoreCard {
        +updateData(score, duration, history)
    }
    class WeeklySleepChart
    class BodyBatteryCard {
        +value() int
        +bodyBatteryChanged(int) signal
    }
    class SleepDialog {
        +score() int
        +duration() QString
    }
    class GarminUiHelper {
        +appStyleSheet()$ QString
        +makeCard(title, layout)$ QFrame*
    }

    class PsocLink
    class QObject
    class IntervalsParser
    class DataLocation
    QMainWindow <|-- MainWindow
    QWidget <|-- TodayTab
    QWidget <|-- WorkoutBuilderTab
    QWidget <|-- ZonesTab
    QWidget <|-- RaceSimulatorTab
    QWidget <|-- GearPrTab
    QWidget <|-- BuildWeatherTab
    QWidget <|-- RoutesJournalTab
    QWidget <|-- HardwareSyncTab
    QWidget <|-- ReadinessGauge
    QWidget <|-- RouteMapWidget
    QWidget <|-- WeeklySleepChart
    QWidget <|-- BuildWeatherChartWidget
    QWidget <|-- WorkoutProfileWidget
    QFrame <|-- SlaapscoreCard
    QFrame <|-- BodyBatteryCard
    QDialog <|-- SleepDialog

    MainWindow *-- TodayTab
    MainWindow *-- WorkoutBuilderTab
    MainWindow *-- ZonesTab
    MainWindow *-- RaceSimulatorTab
    MainWindow *-- GearPrTab
    MainWindow *-- BuildWeatherTab
    MainWindow *-- RoutesJournalTab
    MainWindow *-- HardwareSyncTab

    TodayTab *-- ReadinessGauge
    TodayTab *-- SlaapscoreCard
    TodayTab *-- BodyBatteryCard
    TodayTab ..> SleepDialog
    SlaapscoreCard *-- WeeklySleepChart
    WorkoutBuilderTab *-- WorkoutProfileWidget
    ZonesTab ..> WorkoutBuilderTab : thresholdPaceChanged
    BuildWeatherTab *-- BuildWeatherChartWidget
    RoutesJournalTab *-- RouteMapWidget
    RoutesJournalTab *-- JournalEntry

    QObject <|-- PsocLink
    HardwareSyncTab ..> IntervalsParser : parses the Intervals.icu JSON
    HardwareSyncTab ..> DataLocation : sync writes to the real data folder
    MainWindow ..> DataLocation : DEMO-DATA banner
    QWidget <|-- PsocPanel
    HardwareSyncTab *-- PsocPanel
    PsocPanel ..> PsocLink : connect, test score, events
    MainWindow ..> PsocLink : TodayTab::readinessChanged to sendReadiness
    RaceSimulatorTab ..> PerformanceModel : predict from records
    QOpenGLWidget <|-- SurfaceWidget3D
    RaceSimulatorTab *-- SurfaceWidget3D
    RaceSimulatorTab ..> WeatherSurface : grid and marker
    SurfaceWidget3D ..> WeatherSurface : vertices, triangles, colours
```

**How the UI uses the models:** `TodayTab` uses `ReadinessEngine` and `WorkoutLibrary`; `ZonesTab` owns a
`ZoneCalculator`; `RaceSimulatorTab` uses `RaceSimulatorEngine`, `PerformanceModel` (records from `GearPrStorage`) and `WeatherSurface`, whose numbers `SurfaceWidget3D` draws with OpenGL; `GearPrTab` owns `Repository<RunningShoe>` and
`Repository<PersonalRecord>`; `BuildWeatherTab` uses `BuildWeatherEngine` and `BuildWeatherStorage`;
`WorkoutBuilderTab` keeps `WorkoutPlan` objects and saves them with `WorkoutStorage`;
`HardwareSyncTab` and `RoutesJournalTab` use `HardwareSyncStorage`, and `HardwareSyncTab` converts the Intervals.icu answers with `IntervalsParser`; `HardwareSyncTab` shows the `PsocPanel`, which controls the `PsocLink` that `MainWindow` connects to `TodayTab`; `TodayTab` and `SlaapscoreCard` use `SleepStorage`. All storage classes ask `DataLocation` for their folder (the real `data/` or the demo folder); `main()` calls `DemoDataGenerator::refreshIfDemo()` at startup and `MainWindow` shows the DEMO-DATA banner when `DataLocation::current().isDemo` is true.
