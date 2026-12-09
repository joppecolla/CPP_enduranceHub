#include "models/WorkoutStorage.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringList>
#include <QTextStream>
#include <algorithm>
#include <utility>

namespace endurancehub {

namespace {

const char* kDateFormat = "yyyy-MM-dd";

QString escapeField(QString text) {
    text.replace('%', "%25");
    text.replace('|', "%7C");
    text.replace('\n', "%0A");
    text.remove('\r');
    return text;
}

QString unescapeField(QString text) {
    text.replace("%0A", "\n");
    text.replace("%7C", "|");
    text.replace("%25", "%");
    return text;
}

// Leest een enum-waarde en valt terug op 'fallback' als het getal niet geldig is.
template <typename Enum>
Enum readEnum(const QString& field, int maxValue, Enum fallback) {
    bool ok = false;
    const int value = field.toInt(&ok);
    if (!ok || value < 0 || value > maxValue) return fallback;
    return static_cast<Enum>(value);
}

QDir resolveProjectRootDir() {
    // Zoek omhoog vanaf de applicatiemap (bv. build/Desktop_Qt_..._Debug) naar de projectmap.
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        if (dir.exists("CMakeLists.txt") && dir.exists("src")) return dir;
        if (!dir.cdUp()) break;
    }
    return QDir::current();
}

} // namespace

WorkoutStorage::WorkoutStorage(QString filePath) : filePath_(std::move(filePath)) {}

QString WorkoutStorage::defaultFilePath() {
    return resolveProjectRootDir().filePath("data/workouts.txt");
}

std::vector<WorkoutPlan> WorkoutStorage::load() const {
    std::vector<WorkoutPlan> workouts;

    QFile file(filePath_);
    if (!file.exists()) return workouts;
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw WorkoutStorageException("Kon " + filePath_.toStdString() + " niet openen om te lezen.");
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);

    WorkoutPlan current;
    bool inWorkout = false;

    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.trimmed().isEmpty()) continue;
        const QStringList f = line.split('|');
        const QString& type = f.at(0);

        if (type == "WORKOUT" && f.size() >= 3) {
            current = WorkoutPlan(unescapeField(f.at(1)), QDate::fromString(f.at(2), kDateFormat));
            if (f.size() >= 4) current.setNotes(unescapeField(f.at(3)));
            inWorkout = true;
        } else if (type == "BLOCK" && inWorkout && f.size() >= 3) {
            PlanBlock block;
            block.isRepeat = f.at(1) == "1";
            block.repeatCount = std::max(1, f.at(2).toInt());
            current.addBlock(block);
        } else if (type == "STEP" && inWorkout && f.size() >= 6 && !current.blocks().empty()) {
            PlanStep step;
            step.kind = readEnum(f.at(1), static_cast<int>(StepKind::Cooldown), StepKind::Run);
            step.durationKind = readEnum(f.at(2), static_cast<int>(DurationKind::Distance), DurationKind::Time);
            step.durationValue = std::max(0.0, f.at(3).toDouble());
            step.targetKind = readEnum(f.at(4), static_cast<int>(TargetKind::PaceZone), TargetKind::None);
            step.targetZone = std::clamp(f.at(5).toInt(), 1, 5);
            if (f.size() >= 7) step.notes = unescapeField(f.at(6));
            current.blockAt(current.blocks().size() - 1).steps.push_back(step);
        } else if (type == "END" && inWorkout) {
            // Een workout zonder naam of geldige datum kan de bouwer niet tonen: overslaan.
            if (!current.name().isEmpty() && current.date().isValid()) workouts.push_back(current);
            inWorkout = false;
        }
    }
    return workouts;
}

// Vereiste 38: at least 4 useful const references for variables
// Hieronder: const WorkoutPlan& plan, const PlanBlock& block en const PlanStep& step in de lussen,
// en const QString& type in load(). We lezen enkel, dus geen kopie van elke workout/stap nodig.
void WorkoutStorage::save(const std::vector<WorkoutPlan>& workouts) const {
    QDir().mkpath(QFileInfo(filePath_).absolutePath());

    // QSaveFile schrijft eerst naar een tijdelijk bestand: als de app halverwege crasht,
    // blijft het oude bestand heel.
    QSaveFile file(filePath_);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        throw WorkoutStorageException("Kon " + filePath_.toStdString() + " niet openen om op te slaan.");
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    for (const WorkoutPlan& plan : workouts) {
        out << "WORKOUT|" << escapeField(plan.name()) << '|' << plan.date().toString(kDateFormat)
            << '|' << escapeField(plan.notes()) << '\n';
        for (const PlanBlock& block : plan.blocks()) {
            out << "BLOCK|" << (block.isRepeat ? 1 : 0) << '|' << block.repeatCount << '\n';
            for (const PlanStep& step : block.steps) {
                out << "STEP|" << static_cast<int>(step.kind) << '|'
                    << static_cast<int>(step.durationKind) << '|' << step.durationValue << '|'
                    << static_cast<int>(step.targetKind) << '|' << step.targetZone << '|'
                    << escapeField(step.notes) << '\n';
            }
        }
        out << "END\n";
    }

    out.flush();
    if (!file.commit()) {
        throw WorkoutStorageException("Opslaan in " + filePath_.toStdString() + " is mislukt.");
    }
}

} // namespace endurancehub
