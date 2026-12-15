#include "models/DataLocation.h"

#include <QCoreApplication>
#include <QFile>
#include <QTextStream>

namespace endurancehub {

namespace {

// Echte data = minstens één gegevensregel (niet leeg en geen "# kolommen"-regel) in een van de sync-bestanden.
bool hasRealData(const QDir& dataDir) {
    for (const char* name : DataLocation::kRealDataFiles) {
        QFile file(dataDir.filePath(name));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) continue;

        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (!line.isEmpty() && !line.startsWith('#')) return true;
        }
    }
    return false;
}

} // namespace

DataLocationInfo DataLocation::resolve(const QDir& projectRoot, const QString& overrideDir, bool forceDemo) {
    const QString realDir = QDir::cleanPath(projectRoot.absoluteFilePath("data"));
    const QString demoDir = QDir::cleanPath(projectRoot.absoluteFilePath("data/demo"));

    if (forceDemo) return {demoDir, true};
    if (!overrideDir.isEmpty()) return {QDir::cleanPath(QDir(overrideDir).absolutePath()), false};
    if (hasRealData(QDir(realDir))) return {realDir, false};
    return {demoDir, true};
}

DataLocationInfo DataLocation::current() {
    return resolve(projectRoot(),
                   qEnvironmentVariable("ENDURANCEHUB_DATA_DIR"),
                   qEnvironmentVariable("ENDURANCEHUB_DEMO") == "1");
}

QString DataLocation::realDataDir() {
    const QString overrideDir = qEnvironmentVariable("ENDURANCEHUB_DATA_DIR");
    if (!overrideDir.isEmpty()) return QDir::cleanPath(QDir(overrideDir).absolutePath());
    return QDir::cleanPath(projectRoot().absoluteFilePath("data"));
}

QDir DataLocation::projectRoot() {
    // Zoek omhoog vanaf de applicatiemap (bv. build/Desktop_Qt_..._Debug) naar de projectmap.
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        if (dir.exists("CMakeLists.txt") && dir.exists("src")) return dir;
        if (!dir.cdUp()) break;
    }

    // Fallback: de huidige werkmap en zijn bovenliggende mappen.
    QDir current = QDir::current();
    for (int i = 0; i < 4; ++i) {
        if (current.exists("CMakeLists.txt") && current.exists("src")) return current;
        if (!current.cdUp()) break;
    }
    return QDir::current();
}

} // namespace endurancehub
