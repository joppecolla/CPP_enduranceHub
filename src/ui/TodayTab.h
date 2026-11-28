
#ifndef ENDURANCEHUB_TODAYTAB_H
#define ENDURANCEHUB_TODAYTAB_H

#include <QWidget>

class QComboBox;
class QLabel;
class QSlider;
class QSpinBox;

namespace endurancehub {

class ReadinessGauge;
class SyncMetricBar;

class TodayTab : public QWidget {
    Q_OBJECT

public:
    explicit TodayTab(QWidget* parent = nullptr);

private slots:
    void recalculate();
    void updateValueLabels();

private:
    // Training Readiness
    ReadinessGauge* gauge_;
    QLabel* gaugeSummary_;

    // Herstelparameters
    QSlider* bodyBattery_;
    QSlider* sleepScore_;
    QSlider* soreness_;

    // Visuele herstelbalken
    SyncMetricBar* bodyBatteryBar_;
    SyncMetricBar* sleepScoreBar_;
    SyncMetricBar* sorenessBar_;

    // Waarden bij de sliders
    QLabel* bodyBatteryValue_;
    QLabel* sleepScoreValue_;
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
