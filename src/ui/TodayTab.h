#ifndef ENDURANCEHUB_TODAYTAB_H
#define ENDURANCEHUB_TODAYTAB_H

#include <QWidget>

class QComboBox;
class QLabel;
class QSlider;
class QSpinBox;

namespace endurancehub {

class ReadinessGauge;
class ReadinessTrendChart;
class SlaapscoreCard;
class BodyBatteryCard;

class TodayTab : public QWidget {
    Q_OBJECT

public:
    explicit TodayTab(QWidget* parent = nullptr);

    void setRecoveryValues(int bodyBattery, int sleepScore, int soreness);
    void checkAndPromptDailySleep();

private slots:
    void recalculate();
    void updateValueLabels();

private:
    // Training Readiness & grafiek
    ReadinessGauge* gauge_;
    QLabel* gaugeSummary_;
    ReadinessTrendChart* trendChart_;

    // Garmin-stijl kaarten (Slaapscore vastgezet, Body Battery live aanpasbaar)
    SlaapscoreCard* slaapCard_;
    BodyBatteryCard* bodyBatteryCard_;
    int lockedSleepScore_ = 70;

    // Resterende herstelparameter (spierpijn / soreness)
    QSlider* soreness_;
    QLabel* sorenessValue_;

    // Back-to-Back evaluatie
    QComboBox* firstType_;
    QComboBox* secondType_;
    QSpinBox* gapHours_;

    QLabel* verdictBadge_;
    QLabel* result_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_TODAYTAB_H