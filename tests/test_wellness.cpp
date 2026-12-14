// Vereiste 53: test-driven development (= written test plan or unit tests)
// Deze test is geschreven VOOR de oplossing van bug-ticket #6 ("slaapscore van gisteren wordt als slaapscore
// van vandaag getoond en opgeslagen"). Hij faalt zolang HardwareSyncStorage::findSleepForDay de datum
// negeert en slaagt pas na de fix. Zie de git-geschiedenis van branch fix/issue-6-slaapscore-van-gisteren:
// eerst de commit met deze (falende) test, daarna de commit met de oplossing.
// Wat getest wordt, met het verwachte resultaat:
//  1. alleen gisteren heeft slaapdata       -> er is geen slaap van vandaag (nullptr)   <- de bug
//  2. vandaag en gisteren hebben slaapdata   -> de gegevens van vandaag
//  3. vandaag staat erin maar zonder slaap   -> geen slaap van vandaag (nullptr)        <- de bug
//  4. lege lijst                            -> nullptr
//  5. slaapduur zonder score                 -> telt toch als slaapdata van die dag
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QDate>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "models/hardwaresyncmodels.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

static SyncedWellness entry(const QDate& day, int score, double hours) {
    SyncedWellness w;
    w.dateStr = day.toString("yyyy-MM-dd");
    w.sleepScore = score;
    w.sleepHours = hours;
    return w;
}

int main() {
    const QDate today(2026, 12, 14);
    const QDate yesterday = today.addDays(-1);

    // 1. Alleen gisteren heeft slaapdata: er is nog geen slaap van vandaag
    {
        const std::vector<SyncedWellness> wellness = {entry(yesterday.addDays(-1), 80, 7.5), entry(yesterday, 92, 8.4)};
        CHECK(HardwareSyncStorage::findSleepForDay(wellness, today) == nullptr);
    }

    // 2. Vandaag en gisteren hebben slaapdata: die van vandaag wordt teruggegeven
    {
        const std::vector<SyncedWellness> wellness = {entry(yesterday, 92, 8.4), entry(today, 76, 7.3)};
        const SyncedWellness* found = HardwareSyncStorage::findSleepForDay(wellness, today);
        CHECK(found != nullptr);
        if (found) {
            CHECK(found->sleepScore == 76);
            CHECK(found->dateStr == "2026-12-14");
        }
    }

    // 3. Vandaag staat in de lijst (bv. alleen HRV) maar zonder slaapdata, gisteren wel
    {
        SyncedWellness onlyHrv = entry(today, 0, 0.0);
        onlyHrv.hrvMs = 55;
        const std::vector<SyncedWellness> wellness = {entry(yesterday, 92, 8.4), onlyHrv};
        CHECK(HardwareSyncStorage::findSleepForDay(wellness, today) == nullptr);
    }

    // 4. Lege lijst
    {
        const std::vector<SyncedWellness> wellness;
        CHECK(HardwareSyncStorage::findSleepForDay(wellness, today) == nullptr);
    }

    // 5. Alleen slaapduur, geen score: telt toch als slaapdata
    {
        const std::vector<SyncedWellness> wellness = {entry(today, 0, 6.5)};
        const SyncedWellness* found = HardwareSyncStorage::findSleepForDay(wellness, today);
        CHECK(found != nullptr);
    }

    if (failures == 0) std::cout << "All wellness tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
