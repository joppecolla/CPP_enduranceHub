#pragma once

#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;

namespace endurancehub {

enum class WindDirectionMode {
    Calm,
    Headwind,
    Crosswind,
    Tailwind
};

struct RaceSimulationInput {
    double distanceKm = 10.0;
    double basePaceSecPerKm = 290.0;
    double temperatureC = 14.0;
    double windSpeedKmh = 10.0;
    WindDirectionMode windMode = WindDirectionMode::Calm;
    int elevationGainM = 50;
};

struct RaceSimulationResult {
    double adjustedPaceSecPerKm = 290.0;
    double estimatedTotalSeconds = 2900.0;
    double baselineTotalSeconds = 2900.0;
    double heatDelaySeconds = 0.0;
    double windDelaySeconds = 0.0;
    double elevationDelaySeconds = 0.0;
    QString dominantFactor = "Nauwelijks invloed";
    QString adviceText;
};

class RaceSimulatorEngine {
public:
    static RaceSimulationResult simulate(const RaceSimulationInput& input);
    static QString formatPaceMinSec(double secPerKm);
    static QString formatDurationHms(double totalSeconds);
    static QString formatSignedSeconds(double deltaSeconds);
};

class RaceSimulatorTab : public QWidget {
    Q_OBJECT

public:
    explicit RaceSimulatorTab(QWidget* parent = nullptr);

private slots:
    void applyPresetDistance(double km, const QString& label);
    void onDistanceChanged(double newKm);
    void onTargetTimeEdited();
    void recalculate();

private:
    void syncTimeWidgetsFromPace(double distanceKm, double paceSecPerKm);
    double readTargetTimeSeconds() const;
    void updatePresetButtonStyles(QPushButton* activeBtn);

    QPushButton* btn5k_;
    QPushButton* btn10k_;
    QPushButton* btnHalf_;
    QPushButton* btnMarathon_;
    QString activePresetLabel_;

    QDoubleSpinBox* distanceKm_;
    double previousDistanceKm_ = 10.0;

    QRadioButton* paceModeRadio_;
    QRadioButton* timeModeRadio_;

    QFrame* paceBox_;
    QFrame* timeBox_;

    QSpinBox* paceMin_;
    QSpinBox* paceSec_;

    QSpinBox* targetHours_;
    QSpinBox* targetMin_;
    QSpinBox* targetSec_;

    QDoubleSpinBox* temperatureC_;
    QDoubleSpinBox* windSpeedKmh_;
    QComboBox* windModeCombo_;
    QSpinBox* elevationGainM_;

    QLabel* basePaceSummary_;
    QLabel* adjustedPaceLbl_;
    QLabel* finishTimeLbl_;
    QLabel* deltaTimeLbl_;
    QLabel* factorBadge_;
    QLabel* breakdownLbl_;
    QLabel* adviceLbl_;
};

} // namespace endurancehub