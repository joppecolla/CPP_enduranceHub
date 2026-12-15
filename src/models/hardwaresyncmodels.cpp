#include "models/hardwaresyncmodels.h"

#include "models/DataLocation.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <QTextStream>
#include <algorithm>
#include <cmath>

namespace endurancehub {

namespace {

QString sanitizeField(const QString& input) {
    QString out = input;
    out.replace('|', '/');
    out.replace('\r', ' ');
    out.replace('\n', ' ');
    return out.trimmed();
}

} // namespace

QString SyncedActivity::formattedPace() const {
    if (distanceKm <= 0.05 || movingTimeSec <= 0) {
        return QStringLiteral("--:-- /km");
    }
    const double secPerKm = static_cast<double>(movingTimeSec) / distanceKm;
    const int totalSec = static_cast<int>(std::lround(secPerKm));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return QString("%1:%2 /km")
        .arg(mins)
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString SyncedActivity::formattedDuration() const {
    if (movingTimeSec <= 0) {
        return QStringLiteral("0:00");
    }
    const int hours = movingTimeSec / 3600;
    const int mins = (movingTimeSec % 3600) / 60;
    const int secs = movingTimeSec % 60;
    if (hours > 0) {
        return QString("%1:%2:%3")
        .arg(hours)
            .arg(mins, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QString("%1:%2")
        .arg(mins)
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString SyncedActivity::summaryLine() const {
    QString datePart = dateStr.isEmpty() ? QStringLiteral("Onbekende datum") : dateStr;
    QString titlePart = title.isEmpty() ? QStringLiteral("Activiteit") : title;
    QString line = QString("%1 — %2 (%3 km • %4 • %5 • +%6 m)")
                       .arg(datePart)
                       .arg(titlePart)
                       .arg(distanceKm, 0, 'f', 1)
                       .arg(formattedPace())
                       .arg(formattedDuration())
                       .arg(static_cast<int>(std::lround(elevationGainM)));
    if (avgHrBpm > 0) {
        line += QString(" • %1 bpm").arg(avgHrBpm);
    }
    return line;
}

QString SyncedRoute::summaryLine() const {
    QString namePart = name.isEmpty() ? QStringLiteral("Naamloze route") : name;
    QString typePart = routeType.isEmpty() ? QStringLiteral("Weg / Duur") : routeType;
    QString srcPart = source.isEmpty() ? QStringLiteral("Lokaal") : source;
    QString line = QString("%1 — %2 km • +%3 m • %4 (%5)")
                       .arg(namePart)
                       .arg(distanceKm, 0, 'f', 1)
                       .arg(static_cast<int>(std::lround(elevationGainM)))
                       .arg(typePart)
                       .arg(srcPart);
    if (!gpxPath.isEmpty()) {
        line += QStringLiteral(" • GPX");
    }
    return line;
}

QString SyncedWellness::summaryLine() const {
    QStringList parts;
    parts << (dateStr.isEmpty() ? QStringLiteral("Onbekende datum") : dateStr);
    if (sleepScore > 0) {
        parts << QString("Slaapscore %1").arg(sleepScore);
    }
    if (sleepHours > 0.05) {
        parts << QString("%1 u slaap").arg(sleepHours, 0, 'f', 1);
    }
    if (hrvMs > 0) {
        parts << QString("HRV %1 ms").arg(hrvMs);
    }
    if (restingHrBpm > 0) {
        parts << QString("RustHR %1 bpm").arg(restingHrBpm);
    }
    if (bodyBattery > 0) {
        parts << QString("BB %1").arg(bodyBattery);
    }
    return parts.join(" • ");
}

// De map met de gegevens die de app nu gebruikt: de echte data/ of, zonder echte data, de demo-map (zie DataLocation).
QString HardwareSyncStorage::projectDataDir() {
    return DataLocation::current().dir;
}

QString HardwareSyncStorage::intervalsConfigFilePath() {
    // De API-sleutel staat altijd in de echte map, nooit in de demo-map.
    return QDir(DataLocation::realDataDir()).filePath("intervals_config.txt");
}

QString HardwareSyncStorage::activitiesFilePath() {
    return QDir(projectDataDir()).filePath("synced_activities.txt");
}

QString HardwareSyncStorage::routesFilePath() {
    return QDir(projectDataDir()).filePath("synced_routes.txt");
}

QString HardwareSyncStorage::wellnessFilePath() {
    return QDir(projectDataDir()).filePath("synced_wellness.txt");
}

QString HardwareSyncStorage::realActivitiesFilePath() {
    return QDir(DataLocation::realDataDir()).filePath("synced_activities.txt");
}

QString HardwareSyncStorage::realRoutesFilePath() {
    return QDir(DataLocation::realDataDir()).filePath("synced_routes.txt");
}

QString HardwareSyncStorage::realWellnessFilePath() {
    return QDir(DataLocation::realDataDir()).filePath("synced_wellness.txt");
}

bool HardwareSyncStorage::usingDemoData() {
    return DataLocation::current().isDemo;
}

IntervalsConfig HardwareSyncStorage::loadIntervalsConfig(const QString& filePath) {
    IntervalsConfig cfg;
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return cfg;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        const QString val = line.mid(eq + 1).trimmed();

        if (key == "athlete_id") {
            cfg.athleteId = val;
        } else if (key == "api_key") {
            cfg.apiKey = val;
        } else if (key == "days_back") {
            cfg.daysBack = std::clamp(val.toInt(), 1, 90);
        } else if (key == "auto_sync_routes") {
            cfg.autoSyncRoutes = (val == "1" || val.toLower() == "true");
        } else if (key == "sync_sleep_wellness") {
            cfg.syncSleepWellness = (val == "1" || val.toLower() == "true");
        }
    }
    return cfg;
}

void HardwareSyncStorage::saveIntervalsConfig(const QString& filePath, const IntervalsConfig& cfg) {
    QFileInfo info(filePath);
    QDir().mkpath(info.absolutePath());

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# EnduranceHub Intervals.icu configuratie\n";
    out << "athlete_id=" << sanitizeField(cfg.athleteId) << "\n";
    out << "api_key=" << sanitizeField(cfg.apiKey) << "\n";
    out << "days_back=" << cfg.daysBack << "\n";
    out << "auto_sync_routes=" << (cfg.autoSyncRoutes ? "1" : "0") << "\n";
    out << "sync_sleep_wellness=" << (cfg.syncSleepWellness ? "1" : "0") << "\n";
}

std::vector<SyncedActivity> HardwareSyncStorage::loadActivities(const QString& filePath) {
    std::vector<SyncedActivity> items;
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const QStringList cols = line.split('|');
        if (cols.size() < 7) {
            continue;
        }

        SyncedActivity act;
        act.id = cols[0];
        act.title = cols[1];
        act.dateStr = cols[2];
        act.sportType = cols[3];
        act.distanceKm = cols[4].toDouble();
        act.movingTimeSec = cols[5].toInt();
        act.elevationGainM = cols[6].toDouble();
        act.avgHrBpm = (cols.size() >= 8) ? cols[7].toInt() : 0;
        act.gpxPath = (cols.size() >= 9) ? cols[8] : QString();
        items.push_back(std::move(act));
    }
    return items;
}

void HardwareSyncStorage::saveActivities(const QString& filePath, const std::vector<SyncedActivity>& items) {
    QFileInfo info(filePath);
    QDir().mkpath(info.absolutePath());

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# id|title|dateStr|sportType|distanceKm|movingTimeSec|elevationGainM|avgHrBpm|gpxPath\n";
    for (const auto& a : items) {
        out << sanitizeField(a.id) << '|'
            << sanitizeField(a.title) << '|'
            << sanitizeField(a.dateStr) << '|'
            << sanitizeField(a.sportType) << '|'
            << QString::number(a.distanceKm, 'f', 3) << '|'
            << a.movingTimeSec << '|'
            << QString::number(a.elevationGainM, 'f', 1) << '|'
            << a.avgHrBpm << '|'
            << sanitizeField(a.gpxPath) << '\n';
    }
}

std::vector<SyncedRoute> HardwareSyncStorage::loadRoutes(const QString& filePath) {
    std::vector<SyncedRoute> items;
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const QStringList cols = line.split('|');
        if (cols.size() < 4) {
            continue;
        }

        SyncedRoute r;
        r.name = cols[0];
        r.distanceKm = cols[1].toDouble();
        r.elevationGainM = cols[2].toDouble();
        r.routeType = cols[3];
        r.source = (cols.size() >= 5) ? cols[4] : QStringLiteral("GPX-bestand");
        r.gpxPath = (cols.size() >= 6) ? cols[5] : QString();
        items.push_back(std::move(r));
    }
    return items;
}

void HardwareSyncStorage::saveRoutes(const QString& filePath, const std::vector<SyncedRoute>& items) {
    QFileInfo info(filePath);
    QDir().mkpath(info.absolutePath());

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# name|distanceKm|elevationGainM|routeType|source|gpxPath\n";
    for (const auto& r : items) {
        out << sanitizeField(r.name) << '|'
            << QString::number(r.distanceKm, 'f', 3) << '|'
            << QString::number(r.elevationGainM, 'f', 1) << '|'
            << sanitizeField(r.routeType) << '|'
            << sanitizeField(r.source) << '|'
            << sanitizeField(r.gpxPath) << '\n';
    }
}

std::vector<SyncedWellness> HardwareSyncStorage::loadWellness(const QString& filePath) {
    std::vector<SyncedWellness> items;
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const QStringList cols = line.split('|');
        if (cols.size() < 4) {
            continue;
        }

        SyncedWellness w;
        w.dateStr = cols[0];
        w.sleepScore = cols[1].toInt();
        w.sleepHours = cols[2].toDouble();
        w.restingHrBpm = cols[3].toInt();
        w.hrvMs = (cols.size() >= 5) ? cols[4].toInt() : 0;
        w.bodyBattery = (cols.size() >= 6) ? cols[5].toInt() : 0;
        items.push_back(std::move(w));
    }
    return items;
}

void HardwareSyncStorage::saveWellness(const QString& filePath, const std::vector<SyncedWellness>& items) {
    QFileInfo info(filePath);
    QDir().mkpath(info.absolutePath());

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# dateStr|sleepScore|sleepHours|restingHrBpm|hrvMs|bodyBattery\n";
    for (const auto& w : items) {
        out << sanitizeField(w.dateStr) << '|'
            << w.sleepScore << '|'
            << QString::number(w.sleepHours, 'f', 2) << '|'
            << w.restingHrBpm << '|'
            << w.hrvMs << '|'
            << w.bodyBattery << '\n';
    }
}

// Bug-ticket #6: TodayTab nam het nieuwste item met slaapdata, ook als dat van gisteren was, en bewaarde
// het als slaap van vandaag. Nu moet de datum van het item gelijk zijn aan 'day'.
const SyncedWellness* HardwareSyncStorage::findSleepForDay(const std::vector<SyncedWellness>& wellness,
                                                          const QDate& day) {
    const QString dayStr = day.toString("yyyy-MM-dd");
    for (auto it = wellness.rbegin(); it != wellness.rend(); ++it) {
        if (it->dateStr == dayStr && (it->sleepHours > 0.05 || it->sleepScore > 0)) return &*it;
    }
    return nullptr;
}

} // namespace endurancehub