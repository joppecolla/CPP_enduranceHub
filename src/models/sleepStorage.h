#pragma once
#include <QFile>
#include <QTextStream>
#include <QDate>
#include <QDir>
#include <QStandardPaths>
#include <QPair>
#include <QList>

struct SleepEntry {
    QDate date;
    int score;
    QString duration; // bijv. "7u 17m"
};

class SleepStorage {
public:
    static QString filePath() {
        QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        return dir + "/sleep_history.csv";
    }

    static bool hasTodayEntry(SleepEntry &outEntry) {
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

    static void saveTodayEntry(int score, const QString &duration) {
        QFile file(filePath());
        if (file.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&file);
            out << QDate::currentDate().toString(Qt::ISODate) << ";"
                << score << ";" << duration << "\n";
        }
    }

    static QList<SleepEntry> last7Days() {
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

    static QString qualityLabel(int score) {
        if (score >= 80) return "Uitstekend";
        if (score >= 65) return "Redelijk";
        if (score >= 50) return "Matig";
        return "Slecht";
    }
};