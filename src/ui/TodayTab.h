#pragma once

#include <QList>
#include <QString>
#include <QWidget>

#include "engines/ReadinessEngine.h"
#include "models/sleepStorage.h"

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

namespace endurancehub {

class BodyBatteryCard;
class ReadinessGauge;
class SlaapscoreCard;

class TodayTab : public QWidget {
    Q_OBJECT

public:
    explicit TodayTab(QWidget* parent = nullptr);

    void checkAndPromptDailySleep();
    bool hasTodaySleepData() const;
    int readiness() const { return readiness_; }   // laatst berekende gereedheidsscore (0-100)

signals:
    // Wordt uitgezonden telkens de gereedheidsscore opnieuw berekend is (bv. voor het PSoC-bord).
    void readinessChanged(int score);

private slots:
    void onRecalculate();
    void onEvaluateBackToBack();
    void onEditSleepClicked();
    void onSyncWellnessFromIntervals();

private:
    void refreshDashboard();
    void applySleepScore(int score, const QString& sourceNote);
    bool tryApplySyncedWellness(bool overwriteTodayStorage, bool* sleepApplied = nullptr);

    ReadinessEngine engine_;
    int readiness_{0};

    int sleepScore_{78};
    QString sleepDuration_{"7u 35m"};
    QString sleepSource_{"Nog niet ingevuld vandaag"};
    QList<SleepEntry> sleepHistory_;

    ReadinessGauge* gauge_{nullptr};
    SlaapscoreCard* sleepCard_{nullptr};
    BodyBatteryCard* bodyBatteryCard_{nullptr};

    QSpinBox* sleepSpin_{nullptr};
    QSpinBox* fatigueSpin_{nullptr};
    QSpinBox* hrvSpin_{nullptr};
    QSpinBox* hrvBaselineSpin_{nullptr};
    QComboBox* workoutTypeCombo_{nullptr};
    QSpinBox* durationSpin_{nullptr};
    QPushButton* recalcBtn_{nullptr};

    QComboBox* savedWorkoutCombo_{nullptr};
    QSpinBox* gapHoursSpin_{nullptr};
    QPushButton* evalB2bBtn_{nullptr};
    QLabel* b2bResultLabel_{nullptr};

    QPushButton* syncWellnessBtn_{nullptr};
    QPushButton* editSleepBtn_{nullptr};
    QLabel* statusLabel_{nullptr};
};

} // namespace endurancehub