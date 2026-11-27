#ifndef ENDURANCEHUB_TODAYTAB_H
#define ENDURANCEHUB_TODAYTAB_H

#include <QWidget>

class QComboBox;
class QLabel;
class QProgressBar;
class QSlider;
class QSpinBox;

namespace endurancehub {

class ReadinessGauge;

// "Today" tab: Garmin-style cards for readiness gauge, recovery bars, and double-session check
class TodayTab : public QWidget {
    Q_OBJECT
public:
    explicit TodayTab(QWidget* parent = nullptr);

private slots:
    void recalculate();
    void updateSessionControls();
    void updateValueLabels();

private:
    ReadinessGauge* gauge_;
    QLabel* gaugeSummary_;

    QSpinBox* gapHours_;
    QSlider* bodyBattery_;
    QSlider* sleepScore_;
    QSlider* soreness_;

    QProgressBar* bodyBatteryBar_;
    QProgressBar* sleepScoreBar_;
    QProgressBar* sorenessBar_;

    QLabel* bodyBatteryValue_;
    QLabel* sleepScoreValue_;
    QLabel* sorenessValue_;

    QComboBox* firstType_;
    QSpinBox* firstReps_;
    QSpinBox* firstStepMin_;
    QSpinBox* firstLsdMin_;
    QLabel* firstRepsLabel_;
    QLabel* firstStepMinLabel_;
    QLabel* firstLsdMinLabel_;

    QComboBox* secondType_;
    QSpinBox* secondReps_;
    QSpinBox* secondStepMin_;
    QSpinBox* secondLsdMin_;
    QLabel* secondRepsLabel_;
    QLabel* secondStepMinLabel_;
    QLabel* secondLsdMinLabel_;

    QLabel* verdictBadge_;
    QLabel* result_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_TODAYTAB_H