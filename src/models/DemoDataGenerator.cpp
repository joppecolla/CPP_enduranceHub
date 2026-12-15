#include "models/DemoDataGenerator.h"

#include <QDir>
#include <QFile>
#include <QTextStream>
#include <cmath>
#include <stdexcept>

#include "models/DataLocation.h"

namespace endurancehub {

namespace {

// Vaste patronen (geen willekeur): zo geeft dezelfde dag altijd dezelfde data en blijft de test deterministisch.
// Index 0 is de oudste dag, index 13 is vandaag. De waarden lijken op een gewone trainingsweek: na een korte nacht
// volgt een lagere HRV en Body Battery.
constexpr int kSleepScore[DemoDataGenerator::kDays] = {78, 84, 71, 66, 80, 88, 92, 75, 69, 83, 86, 74, 79, 85};
constexpr double kSleepHours[DemoDataGenerator::kDays] = {7.4, 7.9, 6.8, 6.3, 7.6, 8.1, 8.4, 7.1, 6.6, 7.8, 8.0, 7.0, 7.3, 7.9};
constexpr int kRestingHr[DemoDataGenerator::kDays] = {53, 52, 55, 57, 53, 51, 50, 54, 56, 52, 51, 54, 53, 52};
constexpr int kHrv[DemoDataGenerator::kDays] = {48, 52, 44, 41, 50, 55, 58, 47, 43, 51, 54, 46, 49, 53};
constexpr int kBodyBattery[DemoDataGenerator::kDays] = {72, 80, 65, 58, 75, 85, 90, 70, 62, 78, 84, 68, 74, 82};

struct RunTemplate {
    int daysAgo;
    const char* title;
    double distanceKm;
    int paceSecPerKm;
    double elevationGainM;
    int avgHrBpm;
};

// Titels zonder plaatsnamen of andere persoonlijke gegevens.
constexpr RunTemplate kRuns[] = {
    {0, "Rustige duurloop", 10.2, 330, 40.0, 138},
    {2, "Intervaltraining", 9.5, 285, 25.0, 158},
    {3, "Herstelloop", 6.0, 350, 15.0, 128},
    {5, "Tempoduurloop", 12.4, 300, 55.0, 152},
    {7, "Lange duurloop", 18.0, 325, 90.0, 145},
    {9, "Rustige duurloop", 8.5, 335, 30.0, 136},
    {10, "Heuveltraining", 8.0, 320, 160.0, 155},
    {12, "Herstelloop", 5.5, 355, 10.0, 126},
};

struct RouteTemplate {
    const char* name;
    double distanceKm;
    double elevationGainM;
    const char* routeType;
};

constexpr RouteTemplate kRoutes[] = {
    {"Rondje park", 6.0, 15.0, "Weg / Duur"},
    {"Rivierroute", 12.0, 40.0, "Weg / Duur"},
    {"Bosloop", 9.0, 85.0, "Trail"},
    {"Lange duurroute", 18.0, 90.0, "Weg / Duur"},
};

} // namespace

DemoData DemoDataGenerator::generate(const QDate& today) {
    if (!today.isValid()) {
        throw std::invalid_argument("DemoDataGenerator::generate: ongeldige datum");
    }

    DemoData data;

    for (int i = 0; i < kDays; ++i) {
        SyncedWellness w;
        w.dateStr = today.addDays(i - (kDays - 1)).toString(Qt::ISODate);
        w.sleepScore = kSleepScore[i];
        w.sleepHours = kSleepHours[i];
        w.restingHrBpm = kRestingHr[i];
        w.hrvMs = kHrv[i];
        w.bodyBattery = kBodyBattery[i];
        data.wellness.push_back(w);
    }

    for (const RunTemplate& run : kRuns) {
        SyncedActivity a;
        const QString date = today.addDays(-run.daysAgo).toString(Qt::ISODate);
        a.id = "demo-" + date;
        a.title = run.title;
        a.dateStr = date;
        a.sportType = "Run";
        a.distanceKm = run.distanceKm;
        a.movingTimeSec = static_cast<int>(std::lround(run.distanceKm * run.paceSecPerKm));
        a.elevationGainM = run.elevationGainM;
        a.avgHrBpm = run.avgHrBpm;
        data.activities.push_back(a);
    }

    for (const RouteTemplate& route : kRoutes) {
        SyncedRoute r;
        r.name = route.name;
        r.distanceKm = route.distanceKm;
        r.elevationGainM = route.elevationGainM;
        r.routeType = route.routeType;
        r.source = "Demo";
        data.routes.push_back(r);
    }

    // Records van een gematigd getrainde loper: 4:36, 4:48, 4:56 en 5:13 per km. Het tempo wordt trager naarmate de
    // afstand groeit, en 5 km en 10 km (de korte records) bepalen een Critical Speed van 3,33 m/s met D' = 400 m.
    data.records.push_back(PersonalRecord("5 km", 1380, today.addDays(-60).toString(Qt::ISODate)));
    data.records.push_back(PersonalRecord("10 km", 2880, today.addDays(-45).toString(Qt::ISODate)));
    data.records.push_back(PersonalRecord("Halve marathon", 6240, today.addDays(-90).toString(Qt::ISODate)));
    data.records.push_back(PersonalRecord("Marathon", 13200, today.addDays(-150).toString(Qt::ISODate)));

    return data;
}

void DemoDataGenerator::writeFiles(const QString& dir, const DemoData& data) {
    QDir().mkpath(dir);
    const QDir folder(dir);

    HardwareSyncStorage::saveActivities(folder.filePath("synced_activities.txt"), data.activities);
    HardwareSyncStorage::saveRoutes(folder.filePath("synced_routes.txt"), data.routes);
    HardwareSyncStorage::saveWellness(folder.filePath("synced_wellness.txt"), data.wellness);

    Repository<RunningShoe> shoes;
    Repository<PersonalRecord> records;
    const QString shoeDate = data.wellness.empty() ? QString() : data.wellness.back().dateStr;
    shoes.add(RunningShoe("Demo-loopschoen", 120.0, 800.0, shoeDate));
    for (const PersonalRecord& record : data.records) records.add(record);
    GearPrStorage::saveToFile(folder.filePath("gear_pr_data.txt"), shoes, records);

    // Slaapgeschiedenis voor de weekgrafiek: datum;score;duur, bv. 2026-01-20;85;7u 54m
    QFile sleep(folder.filePath("sleep_history.csv"));
    if (sleep.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QTextStream out(&sleep);
        for (const SyncedWellness& w : data.wellness) {
            const int totalMinutes = static_cast<int>(std::lround(w.sleepHours * 60.0));
            out << w.dateStr << ";" << w.sleepScore << ";" << totalMinutes / 60 << "u " << totalMinutes % 60 << "m\n";
        }
    }
}

bool DemoDataGenerator::refreshIfDemo(const QDate& today) {
    const DataLocationInfo location = DataLocation::current();
    if (!location.isDemo) return false;
    writeFiles(location.dir, generate(today));
    return true;
}

} // namespace endurancehub
