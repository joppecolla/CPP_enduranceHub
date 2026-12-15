// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor DemoDataGenerator: de verzonnen gegevens van de demo-modus. Deze test is geschreven VOOR de
// implementatie: eerst een commit waarin hij faalt (de functie geeft nog niets terug), daarna de commit met de code.
// Alle controles gebruiken een vaste "vandaag" (2026-01-20), zodat de verwachte datums vooraf op papier vastliggen.
// Wat getest wordt, met het verwachte resultaat:
//  1. wellness: 14 opeenvolgende dagen, van 2026-01-07 t/m 2026-01-20; elke dag een slaapscore van 0-100,
//     slaapduur 5-10 uur, HRV 30-80 ms, rusthartslag 40-70 en Body Battery 0-100
//  2. vandaag heeft slaapdata (HardwareSyncStorage::findSleepForDay vindt ze), anders toont de app "geen slaap van vandaag"
//  3. activiteiten: 5 tot 10 hardloopsessies binnen die 14 dagen, unieke id's, afstand en tijd groter dan 0,
//     tempo tussen 3:30 en 7:30 per km, en geen echte plaatsnaam ("Hasselt") in de titel
//  4. routes: minstens 3, met naam, afstand groter dan 0 en bron "Demo" (zo is demo-data herkenbaar)
//  5. records: precies 5 km, 10 km, halve marathon en marathon; de tijden stijgen met de afstand en het tempo wordt
//     trager naarmate de afstand groeit; PerformanceModel kan er een Critical Speed-voorspelling uit maken (R^2 > 0,95)
//  6. dezelfde dag geeft dezelfde data (geen willekeur) en een andere dag verschuift de datums mee
//     (vandaag 2026-02-03 -> eerste wellnessdag 2026-01-21)
//  7. een ongeldige datum geeft std::invalid_argument
//  8. (achteraf geschreven, nadat writeFiles al bestond) de gegevens naar een tijdelijke map schrijven en terug inlezen
//     met de gewone opslagklassen geeft dezelfde aantallen (14 wellness, activiteiten, routes, 4 records) en een
//     sleep_history.csv met 14 regels; de weekgrafiek van de app leest die regels
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QDir>
#include <QFile>
#include <QSet>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "engines/PerformanceModel.h"
#include "models/DemoDataGenerator.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

template <typename F>
static bool throwsInvalidArgument(F&& call) {
    try { call(); } catch (const std::invalid_argument&) { return true; } catch (...) { return false; }
    return false;
}

static QStringList summaries(const DemoData& data) {
    QStringList lines;
    for (const auto& w : data.wellness) lines << w.summaryLine();
    for (const auto& a : data.activities) lines << a.summaryLine();
    for (const auto& r : data.routes) lines << r.summaryLine();
    for (const auto& pr : data.records) lines << pr.summaryLine();
    return lines;
}

int main() {
    const QDate today(2026, 1, 20);
    const DemoData data = DemoDataGenerator::generate(today);

    // 1. Wellness
    CHECK(data.wellness.size() == 14);
    if (data.wellness.size() == 14) {
        CHECK(data.wellness.front().dateStr == "2026-01-07");
        CHECK(data.wellness.back().dateStr == "2026-01-20");
    }
    for (size_t i = 0; i < data.wellness.size(); ++i) {
        const SyncedWellness& w = data.wellness[i];
        CHECK(w.dateStr == today.addDays(-13 + static_cast<int>(i)).toString(Qt::ISODate));
        CHECK(w.sleepScore >= 0 && w.sleepScore <= 100);
        CHECK(w.sleepHours >= 5.0 && w.sleepHours <= 10.0);
        CHECK(w.hrvMs >= 30 && w.hrvMs <= 80);
        CHECK(w.restingHrBpm >= 40 && w.restingHrBpm <= 70);
        CHECK(w.bodyBattery >= 0 && w.bodyBattery <= 100);
    }

    // 2. Vandaag heeft slaapdata
    CHECK(HardwareSyncStorage::findSleepForDay(data.wellness, today) != nullptr);

    // 3. Activiteiten
    CHECK(data.activities.size() >= 5 && data.activities.size() <= 10);
    QSet<QString> ids;
    for (const SyncedActivity& a : data.activities) {
        ids.insert(a.id);
        const QDate day = QDate::fromString(a.dateStr, Qt::ISODate);
        CHECK(day.isValid() && day <= today && day >= today.addDays(-13));
        CHECK(a.sportType == "Run");
        CHECK(a.distanceKm > 0.0 && a.movingTimeSec > 0);
        if (a.distanceKm > 0.0) {
            const double pace = a.movingTimeSec / a.distanceKm;
            CHECK(pace >= 210.0 && pace <= 450.0);
        }
        CHECK(!a.title.isEmpty());
        CHECK(!a.title.contains("Hasselt", Qt::CaseInsensitive));
    }
    CHECK(ids.size() == static_cast<int>(data.activities.size()));

    // 4. Routes
    CHECK(data.routes.size() >= 3);
    for (const SyncedRoute& r : data.routes) {
        CHECK(!r.name.isEmpty());
        CHECK(r.distanceKm > 0.0);
        CHECK(r.source == "Demo");
        CHECK(!r.name.contains("Hasselt", Qt::CaseInsensitive));
    }

    // 5. Records
    CHECK(data.records.size() == 4);
    if (data.records.size() == 4) {
        const QStringList labels = {"5 km", "10 km", "Halve marathon", "Marathon"};
        std::vector<PerformanceRecord> records;
        double previousPace = 0.0;
        for (size_t i = 0; i < 4; ++i) {
            const PersonalRecord& pr = data.records[i];
            CHECK(pr.name() == labels[static_cast<int>(i)]);
            const double km = PerformanceModel::distanceKmFromLabel(pr.name());
            CHECK(km > 0.0);
            if (km > 0.0) {
                const double pace = pr.totalSeconds() / km;
                CHECK(pace > previousPace);
                previousPace = pace;
                records.push_back({km, static_cast<double>(pr.totalSeconds()), 1.0});
            }
            if (i > 0) CHECK(pr.totalSeconds() > data.records[i - 1].totalSeconds());
        }
        if (records.size() == 4) {
            const RacePrediction prediction = PerformanceModel::predictFromRecords(records, 8.0);
            CHECK(prediction.model == PredictionModel::CriticalSpeed);
            CHECK(prediction.fit.rSquared > 0.95);
        }
    }

    // 6. Zelfde dag geeft dezelfde data, een andere dag verschuift de datums
    CHECK(summaries(DemoDataGenerator::generate(today)) == summaries(data));
    {
        const DemoData later = DemoDataGenerator::generate(QDate(2026, 2, 3));
        CHECK(later.wellness.size() == 14);
        if (!later.wellness.empty()) CHECK(later.wellness.front().dateStr == "2026-01-21");
    }

    // 7. Ongeldige datum
    CHECK(throwsInvalidArgument([] { DemoDataGenerator::generate(QDate()); }));

    // 8. Wegschrijven en terug inlezen
    {
        QTemporaryDir dir;
        DemoDataGenerator::writeFiles(dir.path() + "/demo", data);
        const QDir folder(dir.path() + "/demo");
        CHECK(HardwareSyncStorage::loadWellness(folder.filePath("synced_wellness.txt")).size() == data.wellness.size());
        CHECK(HardwareSyncStorage::loadActivities(folder.filePath("synced_activities.txt")).size() == data.activities.size());
        CHECK(HardwareSyncStorage::loadRoutes(folder.filePath("synced_routes.txt")).size() == data.routes.size());

        Repository<RunningShoe> shoes;
        Repository<PersonalRecord> prs;
        GearPrStorage::loadFromFile(folder.filePath("gear_pr_data.txt"), shoes, prs);
        CHECK(prs.size() == 4);

        QFile sleep(folder.filePath("sleep_history.csv"));
        CHECK(sleep.open(QIODevice::ReadOnly | QIODevice::Text));
        CHECK(sleep.readAll().count('\n') == 14);
    }

    if (failures == 0) std::cout << "All demo data tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
