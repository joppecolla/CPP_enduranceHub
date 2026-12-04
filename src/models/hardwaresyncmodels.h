#pragma once

#include <QString>
#include <vector>

namespace endurancehub {

struct IntervalsConfig {
    QString athleteId; // Bijv. "0" voor eigen profiel op Intervals.icu, of eigen athlete ID
    QString apiKey;
    int daysBack = 14;
    bool autoSyncRoutes = true;
    bool syncSleepWellness = true;
};

struct SyncedActivity {
    QString id;
    QString title;
    QString dateStr;
    QString sportType;
    double distanceKm = 0.0;
    int movingTimeSec = 0;
    double elevationGainM = 0.0;
    int avgHrBpm = 0;

    QString formattedPace() const;
    QString formattedDuration() const;
    QString summaryLine() const;
};

struct SyncedRoute {
    QString name;
    double distanceKm = 0.0;
    double elevationGainM = 0.0;
    QString routeType;
    QString source;

    QString summaryLine() const;
};

struct SyncedWellness {
    QString dateStr;
    int sleepScore = 0;
    double sleepHours = 0.0;
    int restingHrBpm = 0;

    QString summaryLine() const;
};

struct SyncRunResult {
    bool success = false;
    QString statusMessage;
    std::vector<SyncedActivity> activities;
    std::vector<SyncedRoute> routes;
    std::vector<SyncedWellness> wellness;
};

class HardwareSyncStorage {
public:
    static QString projectDataDir();
    static QString intervalsConfigFilePath();
    static QString activitiesFilePath();
    static QString routesFilePath();

    static IntervalsConfig loadIntervalsConfig(const QString& filePath);
    static void saveIntervalsConfig(const QString& filePath, const IntervalsConfig& cfg);

    static std::vector<SyncedActivity> loadActivities(const QString& filePath);
    static void saveActivities(const QString& filePath, const std::vector<SyncedActivity>& items);

    static std::vector<SyncedRoute> loadRoutes(const QString& filePath);
    static void saveRoutes(const QString& filePath, const std::vector<SyncedRoute>& items);
};

} // namespace endurancehub