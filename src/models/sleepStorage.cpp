#include "models/sleepStorage.h"

#include "models/DataLocation.h"
#include <QDir>
#include <QFile>
#include <QMap>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>

namespace endurancehub {

QString SleepStorage::filePath() {
    // In demo-modus staat de slaapgeschiedenis in de demo-map, zodat de echte geschiedenis in AppData onaangeroerd blijft.
    const DataLocationInfo location = DataLocation::current();
    if (location.isDemo) {
        QDir().mkpath(location.dir);
        return location.dir + "/sleep_history.csv";
    }

    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/sleep_history.csv";
}

bool SleepStorage::hasTodayEntry(SleepEntry& outEntry) {
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;

    QString todayStr = QDate::currentDate().toString(Qt::ISODate);
    QTextStream in(&file);
    while (!in.atEnd()) {
        QStringList parts = in.readLine().split(';');
        if (parts.size() >= 3 && parts[0] == todayStr) {
            outEntry = {QDate::fromString(parts[0], Qt::ISODate), parts[1].toInt(), parts[2]};
            return true;
        }
    }
    return false;
}

void SleepStorage::saveTodayEntry(int score, const QString& duration) {
    QFile file(filePath());
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << QDate::currentDate().toString(Qt::ISODate) << ";"
            << score << ";" << duration << "\n";
    }
}

QList<SleepEntry> SleepStorage::last7Days() {
    QMap<QDate, SleepEntry> map;
    QFile file(filePath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QStringList p = in.readLine().split(';');
            if (p.size() >= 3) {
                QDate d = QDate::fromString(p[0], Qt::ISODate);
                if (d.isValid()) map[d] = {d, p[1].toInt(), p[2]};
            }
        }
    }

    QList<SleepEntry> result;
    QDate today = QDate::currentDate();
    for (int i = 6; i >= 0; --i) {
        QDate d = today.addDays(-i);
        if (map.contains(d)) result.append(map[d]);
        else result.append({d, 0, "-"});
    }
    return result;
}

QString SleepStorage::qualityLabel(int score) {
    if (score >= 80) return "Uitstekend";
    if (score >= 65) return "Redelijk";
    if (score >= 50) return "Matig";
    return "Slecht";
}

} // namespace endurancehub
