// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor DataLocation: welke map de app gebruikt, de echte "data/" of de demo-map "data/demo/".
// Deze test is geschreven VOOR de implementatie: eerst een commit waarin hij faalt, daarna de commit met de code.
// Elke situatie wordt nagebootst met een tijdelijke projectmap (QTemporaryDir), dus er worden geen echte bestanden gebruikt.
// Wat getest wordt, met het verwachte resultaat (R = de tijdelijke projectmap):
//  1. R/data/synced_wellness.txt heeft een gegevensregel                 -> R/data, geen demo
//  2. er is geen map data/                                               -> R/data/demo, demo
//  3. data/ bestaat maar heeft geen synced_wellness.txt (enkel workouts) -> R/data/demo, demo
//  4. synced_wellness.txt is leeg of heeft enkel de regel "# kolommen"   -> R/data/demo, demo (er is nog niet gesynct)
//  5. een overrideDir wint van de herkenning (ook zonder echte data)     -> die map, geen demo
//  6. forceDemo wint van alles (echte data en overrideDir aanwezig)      -> R/data/demo, demo
//  7. het resultaat is een absoluut pad zonder slash op het einde
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>

#include "models/DataLocation.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

static void writeFile(const QString& path, const QByteArray& content) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) file.write(content);
}

int main() {
    // 1. Echte data
    {
        QTemporaryDir root;
        writeFile(root.path() + "/data/synced_wellness.txt",
                  "# dateStr|sleepScore|sleepHours|restingHrBpm|hrvMs|bodyBattery\n2026-01-20|85|7.4|52|49|80\n");
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), QString(), false);
        CHECK(info.dir == QDir::cleanPath(root.path() + "/data"));
        CHECK(!info.isDemo);
        CHECK(!info.dir.endsWith('/'));
        CHECK(QDir::isAbsolutePath(info.dir));   // 7.
    }

    // 2. Geen data-map
    {
        QTemporaryDir root;
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), QString(), false);
        CHECK(info.dir == QDir::cleanPath(root.path() + "/data/demo"));
        CHECK(info.isDemo);
    }

    // 3. data/ bestaat, maar zonder synced_wellness.txt
    {
        QTemporaryDir root;
        writeFile(root.path() + "/data/workouts.txt", "iets\n");
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), QString(), false);
        CHECK(info.dir == QDir::cleanPath(root.path() + "/data/demo"));
        CHECK(info.isDemo);
    }

    // 4. Leeg bestand of enkel de kolomkop
    {
        QTemporaryDir root;
        writeFile(root.path() + "/data/synced_wellness.txt", "");
        CHECK(DataLocation::resolve(QDir(root.path()), QString(), false).isDemo);
        writeFile(root.path() + "/data/synced_wellness.txt", "# dateStr|sleepScore|sleepHours|restingHrBpm|hrvMs|bodyBattery\n\n");
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), QString(), false);
        CHECK(info.isDemo);
        CHECK(info.dir == QDir::cleanPath(root.path() + "/data/demo"));
    }

    // 5. overrideDir wint van de herkenning
    {
        QTemporaryDir root;
        QTemporaryDir other;
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), other.path(), false);
        CHECK(info.dir == QDir::cleanPath(other.path()));
        CHECK(!info.isDemo);
    }

    // 6. forceDemo wint van alles
    {
        QTemporaryDir root;
        QTemporaryDir other;
        writeFile(root.path() + "/data/synced_wellness.txt", "2026-01-20|85|7.4|52|49|80\n");
        const DataLocationInfo info = DataLocation::resolve(QDir(root.path()), other.path(), true);
        CHECK(info.dir == QDir::cleanPath(root.path() + "/data/demo"));
        CHECK(info.isDemo);
    }

    if (failures == 0) std::cout << "All data location tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
