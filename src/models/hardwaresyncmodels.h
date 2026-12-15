#pragma once

#include <QDate>
#include <QString>
#include <vector>

namespace endurancehub {

struct IntervalsConfig {
    QString athleteId;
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
    QString gpxPath;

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
    QString gpxPath;

    QString summaryLine() const;
};

struct SyncedWellness {
    QString dateStr;
    int sleepScore = 0;
    double sleepHours = 0.0;
    int restingHrBpm = 0;
    int hrvMs = 0;
    int bodyBattery = 0;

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
    static QString wellnessFilePath();

    // Waar een echte synchronisatie of GPX-import naartoe schrijft: altijd de echte map, nooit de demo-map. Zo komen
    // verzonnen demo-gegevens nooit in je echte bestanden, en schakelt de app na een echte sync over op echte data.
    static QString realActivitiesFilePath();
    static QString realRoutesFilePath();
    static QString realWellnessFilePath();
    static bool usingDemoData();

    static IntervalsConfig loadIntervalsConfig(const QString& filePath);
    static void saveIntervalsConfig(const QString& filePath, const IntervalsConfig& cfg);

    static std::vector<SyncedActivity> loadActivities(const QString& filePath);
    static void saveActivities(const QString& filePath, const std::vector<SyncedActivity>& items);

    static std::vector<SyncedRoute> loadRoutes(const QString& filePath);
    static void saveRoutes(const QString& filePath, const std::vector<SyncedRoute>& items);

    static std::vector<SyncedWellness> loadWellness(const QString& filePath);
    static void saveWellness(const QString& filePath, const std::vector<SyncedWellness>& items);

    // De slaapgegevens van de gegeven dag, of nullptr als die dag geen slaapdata heeft.
    // Slaapdata betekent: een slaapscore of slaapduur groter dan 0.
    static const SyncedWellness* findSleepForDay(const std::vector<SyncedWellness>& wellness, const QDate& day);
};

} // namespace endurancehub