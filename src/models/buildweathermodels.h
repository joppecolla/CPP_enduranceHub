#pragma once

#include <QString>
#include <stdexcept>
#include <string>
#include <vector>

namespace endurancehub {

class BuildWeatherException : public std::runtime_error {
public:
    explicit BuildWeatherException(const std::string& message)
        : std::runtime_error(message) {}
};

struct TrainingWeekPlan {
    QString weekLabel;
    QString focusType;
    double plannedKm = 40.0;
    double completedKm = 0.0;
    double temperatureC = 12.0;
    double windKmh = 12.0;
    QString weatherCondition = "Droog";
    int basePaceSecPerKm = 295; // bijv. 4:55 /km
    int targetHrBpm = 152;

    double completionRatio() const;
    double weatherLoadIndex() const;

    // Weersaanpassing voor tempo en hartslag
    int adjustedPaceSecPerKm() const;
    int expectedHrAtBasePace() const;
    int paceDeltaSecPerKm() const;
    int hrDeltaBpm() const;
    QString weatherAdjustmentAdvice() const;

    QString summaryLine() const;
};

struct BuildWeatherSummary {
    double totalPlannedKm = 0.0;
    double totalCompletedKm = 0.0;
    double avgTemperatureC = 0.0;
    double avgWindKmh = 0.0;
    int avgAdjustedPaceSecPerKm = 0;
    int avgExpectedHrBpm = 0;
    QString toughestWeatherWeek = "-";
};

class BuildWeatherEngine {
public:
    static BuildWeatherSummary summarize(const std::vector<TrainingWeekPlan>& weeks);
    static std::vector<TrainingWeekPlan> defaultSeedWeeks();
    static QString formatPaceSecPerKm(int totalSec);
};

class BuildWeatherStorage {
public:
    static QString projectDataFilePath();
    static void saveToFile(const QString& filePath, const std::vector<TrainingWeekPlan>& weeks);
    static std::vector<TrainingWeekPlan> loadFromFile(const QString& filePath);
};

} // namespace endurancehub