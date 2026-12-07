#pragma once

#include <QDate>
#include <QList>
#include <QString>

namespace endurancehub {

struct SleepEntry {
    QDate date;
    int score = 0;
    QString duration; // bijv. "7u 17m"
};

// Leest en schrijft de dagelijkse slaapscores naar sleep_history.csv (één regel per dag).
class SleepStorage {
public:
    static QString filePath();
    static bool hasTodayEntry(SleepEntry& outEntry);
    static void saveTodayEntry(int score, const QString& duration);
    static QList<SleepEntry> last7Days();
    static QString qualityLabel(int score);
};

} // namespace endurancehub
