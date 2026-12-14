// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan en unit tests voor WorkoutStorage (bug-ticket #2: workouts bleven niet bewaard). Deze tests zijn
// geschreven nadat de klasse bestond; ze bewaken dat opslaan en inladen elkaars omgekeerde blijven.
// Elke test gebruikt een tijdelijke map, dus het echte data/workouts.txt wordt nooit aangeraakt.
// Wat getest wordt, met het verwachte resultaat:
//  1. bestand bestaat niet            -> load() geeft een lege lijst (eerste keer opstarten);
//  2. opslaan en weer inladen          -> exact dezelfde workouts terug (naam, datum, notities, blokken, stappen),
//                                         gecontroleerd met WorkoutPlan::operator==;
//  3. speciale tekens in naam/notities -> '|', '%' en een nieuwe regel blijven behouden (escaping);
//  4. opnieuw opslaan                  -> overschrijft het bestand, er blijven geen oude workouts over;
//  5. kapotte of onvolledige regels    -> worden overgeslagen, de geldige workout blijft over;
//  6. niet-schrijfbaar pad             -> save() gooit WorkoutStorageException.
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QDate>
#include <QFile>
#include <QString>
#include <QTemporaryDir>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "models/WorkoutPlan.h"
#include "models/WorkoutStorage.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

// Een workout met een losse stap en een herhalingsblok, zodat alle soorten regels gebruikt worden.
static WorkoutPlan makePlan(const QString& name, const QDate& date) {
    WorkoutPlan plan(name, date);
    plan.setNotes("rustig inlopen");

    PlanBlock warmup = WorkoutPlan::makeStep(StepKind::Warmup);
    plan.addBlock(warmup);

    PlanBlock repeat = WorkoutPlan::makeRepeat();
    repeat.repeatCount = 5;
    repeat.steps[0].durationValue = 0.75;
    repeat.steps[0].notes = "tempo 3:45";
    plan.addBlock(repeat);
    return plan;
}

static void writeFile(const QString& path, const QByteArray& content) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) file.write(content);
}

int main() {
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath("workouts.txt");

    // 1. Bestand bestaat niet: lege lijst, geen uitzondering
    {
        WorkoutStorage storage(path);
        CHECK(storage.load().empty());
    }

    // 2. Opslaan en inladen geeft hetzelfde terug
    {
        WorkoutStorage storage(path);
        const std::vector<WorkoutPlan> saved = {makePlan("Tempoduurloop", QDate(2026, 12, 10)),
                                                makePlan("Intervallen", QDate(2026, 12, 12))};
        storage.save(saved);

        const std::vector<WorkoutPlan> loaded = storage.load();
        CHECK(loaded.size() == 2);
        if (loaded.size() == 2) {
            CHECK(loaded[0] == saved[0]);
            CHECK(loaded[1] == saved[1]);
            CHECK(loaded[1].blocks().size() == 2);
            CHECK(loaded[1].blocks()[1].isRepeat);
            CHECK(loaded[1].blocks()[1].repeatCount == 5);
        }
    }

    // 3. Speciale tekens blijven behouden
    {
        WorkoutStorage storage(path);
        WorkoutPlan plan = makePlan("Naam | met % teken", QDate(2026, 12, 14));
        plan.setNotes("regel 1\nregel 2 | 100%");
        storage.save({plan});

        const std::vector<WorkoutPlan> loaded = storage.load();
        CHECK(loaded.size() == 1);
        if (loaded.size() == 1) {
            CHECK(loaded[0].name() == "Naam | met % teken");
            CHECK(loaded[0].notes() == "regel 1\nregel 2 | 100%");
            CHECK(loaded[0] == plan);
        }
    }

    // 4. Opnieuw opslaan overschrijft: een eerdere workout verdwijnt
    {
        WorkoutStorage storage(path);
        storage.save({makePlan("A", QDate(2026, 12, 1)), makePlan("B", QDate(2026, 12, 2))});
        storage.save({makePlan("C", QDate(2026, 12, 3))});

        const std::vector<WorkoutPlan> loaded = storage.load();
        CHECK(loaded.size() == 1);
        if (!loaded.empty()) CHECK(loaded[0].name() == "C");
    }

    // 5. Kapotte regels worden overgeslagen
    {
        writeFile(path,
                  "dit is zomaar een regel\n"
                  "WORKOUT|Zonder datum|geen-datum|\n"
                  "BLOCK|0|1\n"
                  "END\n"
                  "STEP|2|1|5|0|2|losse stap zonder workout\n"
                  "WORKOUT|Geldig|2026-12-20|goed\n"
                  "BLOCK|0|1\n"
                  "STEP|1|1|10|0|2|\n"
                  "END\n");

        WorkoutStorage storage(path);
        const std::vector<WorkoutPlan> loaded = storage.load();
        CHECK(loaded.size() == 1);
        if (!loaded.empty()) {
            CHECK(loaded[0].name() == "Geldig");
            CHECK(loaded[0].notes() == "goed");
            CHECK(loaded[0].stepCount() == 1);
        }
    }

    // 6. Niet-schrijfbaar pad: save() gooit een uitzondering.
    // "bestand.txt" is een gewoon bestand, dus daarin kan geen map "workouts.txt" aangemaakt worden.
    {
        writeFile(dir.filePath("bestand.txt"), "x");
        WorkoutStorage storage(dir.filePath("bestand.txt/workouts.txt"));

        bool thrown = false;
        try { storage.save({makePlan("X", QDate(2026, 12, 1))}); }
        catch (const WorkoutStorageException&) { thrown = true; }
        CHECK(thrown);
    }

    if (failures == 0) std::cout << "All workout storage tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
