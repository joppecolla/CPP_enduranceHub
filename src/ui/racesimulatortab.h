#pragma once

#include <QWidget>

#include "engines/RaceSimulatorEngine.h"

class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;

namespace endurancehub {

class SurfaceWidget3D;

class RaceSimulatorTab : public QWidget {
    Q_OBJECT

public:
    explicit RaceSimulatorTab(QWidget* parent = nullptr);

private slots:
    void applyPresetDistance(double km, const QString& label);
    void onDistanceChanged(double newKm);
    void onTargetTimeEdited();
    void recalculate();
    void predictFromRecords();

private:
    void syncTimeWidgetsFromPace(double distanceKm, double paceSecPerKm);
    double readTargetTimeSeconds() const;
    void updatePresetButtonStyles(QPushButton* activeBtn);
    void updateWeatherSurface(const RaceSimulationInput& input);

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

    SurfaceWidget3D* surface3D_;
    QLabel* surfaceInfoLbl_;

    QPushButton* predictBtn_;
    QLabel* predictInfoLbl_;
};

} // namespace endurancehub