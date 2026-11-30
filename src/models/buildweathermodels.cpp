#include "models/BuildWeatherModels.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace endurancehub {

namespace {

QString escapeField(const QString& text) {
    QString out = text;
    out.replace('%', "%25");
    out.replace('|', "%7C");
    out.replace('\n', " ");
    return out;
}

QString unescapeField(const QString& text) {
    QString out = text;
    out.replace("%7C", "|");
    out.replace("%25", "%");
    return out;
}

QDir resolveProjectRootDir() {
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        if (dir.exists("CMakeLists.txt") && dir.exists("src")) {
            return dir;
        }
        if (!dir.cdUp()) {
            break;
        }
    }

    QDir current = QDir::current();
    for (int i = 0; i < 4; ++i) {
        if (current.exists("CMakeLists.txt") && current.exists("src")) {
            return current;
        }
        if (!current.cdUp()) {
            break;
        }
    }

    return QDir::current();
}

} // namespace

double TrainingWeekPlan::completionRatio() const {
    if (plannedKm <= 0.0) {
        return 0.0;
    }
    return std::clamp(completedKm / plannedKm, 0.0, 1.5);
}

double TrainingWeekPlan::weatherLoadIndex() const {
    const double heatPenalty = std::max(0.0, temperatureC - 16.0) * 1.4;
    const double coldPenalty = std::max(0.0, 4.0 - temperatureC) * 0.8;
    const double windPenalty = std::max(0.0, windKmh - 12.0) * 0.7;
    const double rainPenalty = (weatherCondition.contains("Regen", Qt::CaseInsensitive) ||
                                weatherCondition.contains("Nat", Qt::CaseInsensitive))
                                   ? 6.0
                                   : 0.0;
    return heatPenalty + coldPenalty + windPenalty + rainPenalty;
}

int TrainingWeekPlan::paceDeltaSecPerKm() const {
    // Referentietemperatuur ~12 °C: boven 15 °C wordt tempo rustiger (meer sec/km)
    double delta = 0.0;
    if (temperatureC > 15.0) {
        delta += (temperatureC - 15.0) * 1.1;
    } else if (temperatureC < 3.0) {
        // Lichte correctie bij erg koude start/lucht
        delta += (3.0 - temperatureC) * 0.4;
    }

    if (windKmh > 15.0) {
        delta += (windKmh - 15.0) * 0.35;
    }

    if (weatherCondition.contains("Warm", Qt::CaseInsensitive)) {
        delta += 2.0;
    } else if (weatherCondition.contains("Regen", Qt::CaseInsensitive)) {
        delta += 2.0;
    }

    return static_cast<int>(std::lround(std::clamp(delta, -5.0, 30.0)));
}

int TrainingWeekPlan::adjustedPaceSecPerKm() const {
    return std::max(150, basePaceSecPerKm + paceDeltaSecPerKm());
}

int TrainingWeekPlan::hrDeltaBpm() const {
    // Bij warmte stijgt hartslag bij gelijk tempo; bij felle kou/wind ook lichte stijging
    double delta = 0.0;
    if (temperatureC > 14.0) {
        delta += (temperatureC - 14.0) * 1.15;
    } else if (temperatureC < 5.0) {
        delta += (5.0 - temperatureC) * 0.45;
    }

    if (windKmh > 18.0) {
        delta += (windKmh - 18.0) * 0.25;
    }

    if (weatherCondition.contains("Warm", Qt::CaseInsensitive)) {
        delta += 2.0;
    }

    return static_cast<int>(std::lround(std::clamp(delta, -6.0, 22.0)));
}

int TrainingWeekPlan::expectedHrAtBasePace() const {
    return std::clamp(targetHrBpm + hrDeltaBpm(), 85, 210);
}

QString TrainingWeekPlan::weatherAdjustmentAdvice() const {
    if (temperatureC >= 20.0 || weatherCondition.contains("Warm", Qt::CaseInsensitive)) {
        return "Warm weer: hartslag stijgt sneller bij gelijk tempo. Loop op hartslag/gevoel en laat het tempo iets zakken.";
    }
    if (temperatureC <= 4.0 || weatherCondition.contains("Koud", Qt::CaseInsensitive)) {
        return "Koud weer: neem ruim de tijd om warm te draaien en let op stijvere spieren in de eerste kilometers.";
    }
    if (windKmh >= 20.0 || weatherCondition.contains("Winderig", Qt::CaseInsensitive)) {
        return "Veel wind: hou op stukken met tegenwind je hartslag stabiel en mik op een gelijkmatige inspanning.";
    }
    return "Gemiddelde omstandigheden: basistempo en hartslagzones sluiten goed op elkaar aan.";
}

QString TrainingWeekPlan::summaryLine() const {
    return QString("%1  •  %2/%3 km  •  %4 °C  •  %5 /km (%6 bpm)")
        .arg(weekLabel)
        .arg(completedKm, 0, 'f', 1)
        .arg(plannedKm, 0, 'f', 1)
        .arg(temperatureC, 0, 'f', 1)
        .arg(BuildWeatherEngine::formatPaceSecPerKm(adjustedPaceSecPerKm()))
        .arg(expectedHrAtBasePace());
}

QString BuildWeatherEngine::formatPaceSecPerKm(int totalSec) {
    const int clamped = std::max(0, totalSec);
    const int m = clamped / 60;
    const int s = clamped % 60;
    return QString("%1:%2").arg(m).arg(s, 2, 10, QLatin1Char('0'));
}

BuildWeatherSummary BuildWeatherEngine::summarize(const std::vector<TrainingWeekPlan>& weeks) {
    BuildWeatherSummary s;
    if (weeks.empty()) {
        return s;
    }

    double sumTemp = 0.0;
    double sumWind = 0.0;
    double sumPace = 0.0;
    double sumHr = 0.0;
    double maxLoad = -1.0;

    for (const auto& w : weeks) {
        s.totalPlannedKm += std::max(0.0, w.plannedKm);
        s.totalCompletedKm += std::max(0.0, w.completedKm);
        sumTemp += w.temperatureC;
        sumWind += w.windKmh;
        sumPace += static_cast<double>(w.adjustedPaceSecPerKm());
        sumHr += static_cast<double>(w.expectedHrAtBasePace());

        const double load = w.weatherLoadIndex();
        if (load > maxLoad) {
            maxLoad = load;
            s.toughestWeatherWeek = w.weekLabel;
        }
    }

    const double count = static_cast<double>(weeks.size());
    s.avgTemperatureC = sumTemp / count;
    s.avgWindKmh = sumWind / count;
    s.avgAdjustedPaceSecPerKm = static_cast<int>(std::lround(sumPace / count));
    s.avgExpectedHrBpm = static_cast<int>(std::lround(sumHr / count));
    return s;
}

std::vector<TrainingWeekPlan> BuildWeatherEngine::defaultSeedWeeks() {
    return {
        {"Week 1 • Basis", "Rustige opbouw", 36.0, 36.0, 11.0, 12.0, "Droog", 310, 146},
        {"Week 2 • Duur", "Aeroob volume", 42.0, 40.5, 9.5, 18.0, "Winderig", 305, 148},
        {"Week 3 • Tempo", "Drempel & tempo", 46.0, 46.0, 13.0, 10.0, "Droog", 285, 160},
        {"Week 4 • Herstel", "Herstelweek", 32.0, 32.0, 4.0, 22.0, "Koud / fris", 320, 142},
        {"Week 5 • Piek", "Wedstrijdspecifiek", 50.0, 44.0, 21.5, 14.0, "Warm / zonnig", 290, 158},
        {"Week 6 • Taper", "Afbouw richting race", 34.0, 20.0, 14.0, 9.0, "Droog", 300, 150}
    };
}

QString BuildWeatherStorage::projectDataFilePath() {
    QDir root = resolveProjectRootDir();
    if (!root.exists("data")) {
        root.mkpath("data");
    }
    return root.filePath("data/build_weather_data.txt");
}

void BuildWeatherStorage::saveToFile(const QString& filePath, const std::vector<TrainingWeekPlan>& weeks) {
    QFileInfo info(filePath);
    if (!info.dir().exists()) {
        info.dir().mkpath(".");
    }

    std::ofstream out(filePath.toStdString(), std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw BuildWeatherException("Kon data/build_weather_data.txt niet openen om op te slaan.");
    }

    for (const auto& w : weeks) {
        out << escapeField(w.weekLabel).toStdString() << "|"
            << escapeField(w.focusType).toStdString() << "|"
            << w.plannedKm << "|"
            << w.completedKm << "|"
            << w.temperatureC << "|"
            << w.windKmh << "|"
            << escapeField(w.weatherCondition).toStdString() << "|"
            << w.basePaceSecPerKm << "|"
            << w.targetHrBpm << "\n";
    }
}

std::vector<TrainingWeekPlan> BuildWeatherStorage::loadFromFile(const QString& filePath) {
    std::ifstream in(filePath.toStdString(), std::ios::in);
    if (!in.is_open()) {
        throw BuildWeatherException("Bestand data/build_weather_data.txt nog niet gevonden.");
    }

    std::vector<TrainingWeekPlan> result;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream ss(line);
        std::string labelPart, focusPart, planPart, compPart, tempPart, windPart, condPart, pacePart, hrPart;
        if (std::getline(ss, labelPart, '|') &&
            std::getline(ss, focusPart, '|') &&
            std::getline(ss, planPart, '|') &&
            std::getline(ss, compPart, '|') &&
            std::getline(ss, tempPart, '|') &&
            std::getline(ss, windPart, '|') &&
            std::getline(ss, condPart, '|')) {
            TrainingWeekPlan plan;
            plan.weekLabel = unescapeField(QString::fromStdString(labelPart));
            plan.focusType = unescapeField(QString::fromStdString(focusPart));
            plan.plannedKm = std::stod(planPart);
            plan.completedKm = std::stod(compPart);
            plan.temperatureC = std::stod(tempPart);
            plan.windKmh = std::stod(windPart);
            plan.weatherCondition = unescapeField(QString::fromStdString(condPart));

            if (std::getline(ss, pacePart, '|')) {
                plan.basePaceSecPerKm = std::stoi(pacePart);
            }
            if (std::getline(ss, hrPart)) {
                plan.targetHrBpm = std::stoi(hrPart);
            }
            result.push_back(plan);
        }
    }
    return result;
}

} // namespace endurancehub