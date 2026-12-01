#include "ui/RaceSimulatorTab.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "ui/GarminUiHelper.h"

namespace endurancehub {

RaceSimulationResult RaceSimulatorEngine::simulate(const RaceSimulationInput& input) {
    const double dist = std::max(0.5, input.distanceKm);
    const double basePace = std::max(120.0, input.basePaceSecPerKm);
    const double baselineTotal = basePace * dist;

    double heatFactor = 0.0;
    if (input.temperatureC > 15.0) {
        const double overC = input.temperatureC - 15.0;
        heatFactor = overC * 0.0038 + std::max(0.0, overC - 10.0) * 0.0022;
    }

    const double windMs = std::max(0.0, input.windSpeedKmh) / 3.6;
    const double runnerMs = 1000.0 / basePace;
    const double relSpeed = std::max(0.5, runnerMs + windMs);
    const double relTailSpeed = std::max(0.5, runnerMs - windMs * 0.5);

    double windFactor = 0.0;
    switch (input.windMode) {
    case WindDirectionMode::Headwind: {
        const double ratio = (relSpeed * relSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.28, 0.0, 0.25);
        break;
    }
    case WindDirectionMode::Crosswind: {
        const double ratio = (relSpeed * relSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.11, 0.0, 0.10);
        break;
    }
    case WindDirectionMode::Tailwind: {
        const double ratio = (relTailSpeed * relTailSpeed) / std::max(0.25, runnerMs * runnerMs);
        windFactor = std::clamp((ratio - 1.0) * 0.14, -0.05, 0.0);
        break;
    }
    case WindDirectionMode::Calm:
    default:
        windFactor = 0.0;
        break;
    }

    const double elevMeters = std::max(0, input.elevationGainM);
    const double paceScale = std::clamp(basePace / 300.0, 0.82, 1.25);
    const double elevationDelay = (elevMeters / 100.0) * 11.0 * paceScale;

    const double heatDelay = baselineTotal * heatFactor;
    const double windDelay = baselineTotal * windFactor;

    const double totalSeconds = std::max(60.0, baselineTotal + heatDelay + windDelay + elevationDelay);
    const double adjustedPace = totalSeconds / dist;

    RaceSimulationResult res;
    res.adjustedPaceSecPerKm = adjustedPace;
    res.estimatedTotalSeconds = totalSeconds;
    res.baselineTotalSeconds = baselineTotal;
    res.heatDelaySeconds = heatDelay;
    res.windDelaySeconds = windDelay;
    res.elevationDelaySeconds = elevationDelay;

    const double posHeat = std::max(0.0, heatDelay);
    const double posWind = std::max(0.0, windDelay);
    const double posElev = std::max(0.0, elevationDelay);

    if (posHeat < 5.0 && posWind < 5.0 && posElev < 5.0) {
        res.dominantFactor = "Nauwelijks invloed";
        res.adviceText = "Weer en hoogtemeters doen hier bijna niets; je kunt gewoon op je geplande tempo lopen.";
    } else if (posElev >= posHeat && posElev >= posWind) {
        res.dominantFactor = "Klimwerk";
        res.adviceText = "Klimwerk kost nu de meeste tijd. Hou het rustig omhoog en pak je meters op het vlakke.";
    } else if (posHeat >= posWind && posHeat >= posElev) {
        res.dominantFactor = "Warmte";
        res.adviceText = "Warmte kost nu de meeste tijd. Start iets rustiger dan je doel en blijf goed drinken.";
    } else {
        res.dominantFactor = "Wind";
        res.adviceText = "Wind kost nu de meeste tijd. Zoek beschutting waar het kan en loop op gevoel.";
    }

    return res;
}

QString RaceSimulatorEngine::formatPaceMinSec(double secPerKm) {
    const int totalSec = std::max(0, static_cast<int>(std::lround(secPerKm)));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    return QString("%1:%2 /km")
        .arg(mins)
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString RaceSimulatorEngine::formatDurationHms(double totalSeconds) {
    const int totalSec = std::max(0, static_cast<int>(std::lround(totalSeconds)));
    const int hours = totalSec / 3600;
    const int mins = (totalSec % 3600) / 60;
    const int secs = totalSec % 60;
    if (hours > 0) {
        return QString("%1:%2:%3")
        .arg(hours)
            .arg(mins, 2, 10, QLatin1Char('0'))
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QString("%1:%2")
        .arg(mins, 2, 10, QLatin1Char('0'))
        .arg(secs, 2, 10, QLatin1Char('0'));
}

QString RaceSimulatorEngine::formatSignedSeconds(double deltaSeconds) {
    const int rounded = static_cast<int>(std::lround(deltaSeconds));
    if (rounded == 0) {
        return "±0s t.o.v. doel";
    }
    const QString sign = rounded > 0 ? "+" : "-";
    const int absSec = std::abs(rounded);
    const int mins = absSec / 60;
    const int secs = absSec % 60;
    if (mins > 0) {
        return QString("%1%2:%3 t.o.v. doel")
        .arg(sign)
            .arg(mins)
            .arg(secs, 2, 10, QLatin1Char('0'));
    }
    return QString("%1%2s t.o.v. doel").arg(sign).arg(absSec);
}

RaceSimulatorTab::RaceSimulatorTab(QWidget* parent)
    : QWidget(parent),
    btn5k_(GarminUiHelper::makeSecondaryButton("5 km")),
    btn10k_(GarminUiHelper::makeSecondaryButton("10 km")),
    btnHalf_(GarminUiHelper::makeSecondaryButton("Halve marathon")),
    btnMarathon_(GarminUiHelper::makeSecondaryButton("Marathon")),
    activePresetLabel_("10 km"),
    distanceKm_(GarminUiHelper::makeDoubleSpinBox(0.5, 250.0, 10.0, 2, 0.5, " km", 120)),
    previousDistanceKm_(10.0),
    paceModeRadio_(new QRadioButton("Doeltempo (min/km)")),
    timeModeRadio_(new QRadioButton("Doeltijd (u:mm:ss)")),
    paceBox_(new QFrame),
    timeBox_(new QFrame),
    paceMin_(GarminUiHelper::makeSpinBox(2, 20, 4, " min", 90)),
    paceSec_(GarminUiHelper::makeSpinBox(0, 59, 50, " s", 85)),
    targetHours_(GarminUiHelper::makeSpinBox(0, 24, 0, " u", 80)),
    targetMin_(GarminUiHelper::makeSpinBox(0, 59, 48, " m", 80)),
    targetSec_(GarminUiHelper::makeSpinBox(0, 59, 20, " s", 80)),
    temperatureC_(GarminUiHelper::makeDoubleSpinBox(-15.0, 45.0, 14.0, 1, 1.0, " °C", 105)),
    windSpeedKmh_(GarminUiHelper::makeDoubleSpinBox(0.0, 90.0, 10.0, 1, 2.0, " km/u", 110)),
    windModeCombo_(GarminUiHelper::makeComboBox({"Geen / rustig", "Tegenwind", "Zijwind", "Meewind"}, 150)),
    elevationGainM_(GarminUiHelper::makeSpinBox(0, 10000, 50, " m", 110)),
    basePaceSummary_(new QLabel),
    adjustedPaceLbl_(new QLabel),
    finishTimeLbl_(new QLabel),
    deltaTimeLbl_(new QLabel),
    factorBadge_(GarminUiHelper::makeBadge("Meeste invloed", GarminUiHelper::BadgeTone::Neutral)),
    breakdownLbl_(new QLabel),
    adviceLbl_(new QLabel) {
    for (QPushButton* b : {btn5k_, btn10k_, btnHalf_, btnMarathon_}) {
        b->setCheckable(true);
    }

    paceModeRadio_->setChecked(true);
    auto* modeGroup = new QButtonGroup(this);
    modeGroup->addButton(paceModeRadio_);
    modeGroup->addButton(timeModeRadio_);

    windModeCombo_->setCurrentIndex(0);

    auto* presetRow = new QHBoxLayout;
    presetRow->setSpacing(8);
    presetRow->addWidget(btn5k_);
    presetRow->addWidget(btn10k_);
    presetRow->addWidget(btnHalf_);
    presetRow->addWidget(btnMarathon_);
    presetRow->addStretch();

    auto* distRow = new QHBoxLayout;
    distRow->setSpacing(10);
    distRow->addWidget(GarminUiHelper::makeSectionLabel("Afstand:", 85));
    distRow->addWidget(distanceKm_);
    distRow->addStretch();

    auto* modeRow = new QHBoxLayout;
    modeRow->setSpacing(18);
    modeRow->addWidget(paceModeRadio_);
    modeRow->addWidget(timeModeRadio_);
    modeRow->addStretch();

    auto* paceInner = new QHBoxLayout;
    paceInner->setContentsMargins(10, 6, 10, 6);
    paceInner->setSpacing(8);
    auto* paceLbl = GarminUiHelper::makeSectionLabel("Doeltempo:", 85);
    paceLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #334155; border: none; background: transparent;");
    paceInner->addWidget(paceLbl);
    paceInner->addWidget(paceMin_);
    paceInner->addWidget(paceSec_);
    paceInner->addStretch();
    paceBox_->setLayout(paceInner);
    paceBox_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto* timeInner = new QHBoxLayout;
    timeInner->setContentsMargins(10, 6, 10, 6);
    timeInner->setSpacing(8);
    auto* timeLbl = GarminUiHelper::makeSectionLabel("Doeltijd:", 85);
    timeLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #334155; border: none; background: transparent;");
    timeInner->addWidget(timeLbl);
    timeInner->addWidget(targetHours_);
    timeInner->addWidget(targetMin_);
    timeInner->addWidget(targetSec_);
    timeInner->addStretch();
    timeBox_->setLayout(timeInner);
    timeBox_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    basePaceSummary_->setProperty("mutedText", true);

    auto* goalLayout = new QVBoxLayout;
    goalLayout->setSpacing(8);
    goalLayout->addLayout(presetRow);
    goalLayout->addLayout(distRow);
    goalLayout->addLayout(modeRow);
    goalLayout->addWidget(paceBox_);
    goalLayout->addWidget(timeBox_);
    goalLayout->addWidget(basePaceSummary_);
    QFrame* goalCard = GarminUiHelper::makeCard("Afstand & doelkeuze", goalLayout);
    goalCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    auto* condGrid = new QGridLayout;
    condGrid->setHorizontalSpacing(12);
    condGrid->setVerticalSpacing(10);

    condGrid->addWidget(GarminUiHelper::makeSectionLabel("Temperatuur:"), 0, 0);
    condGrid->addWidget(temperatureC_, 0, 1);

    condGrid->addWidget(GarminUiHelper::makeSectionLabel("Hoogtemeters (D+):"), 0, 2);
    condGrid->addWidget(elevationGainM_, 0, 3);

    condGrid->addWidget(GarminUiHelper::makeSectionLabel("Windsnelheid:"), 1, 0);
    condGrid->addWidget(windSpeedKmh_, 1, 1);

    condGrid->addWidget(GarminUiHelper::makeSectionLabel("Windrichting:"), 1, 2);
    condGrid->addWidget(windModeCombo_, 1, 3);

    condGrid->setRowStretch(2, 0);
    QFrame* condCard = GarminUiHelper::makeCard("Weers- & parcoursinvloeden", condGrid);
    condCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    adjustedPaceLbl_->setProperty("metricValue", true);
    finishTimeLbl_->setProperty("metricAccent", true);
    deltaTimeLbl_->setProperty("mutedText", true);

    factorBadge_->setAlignment(Qt::AlignCenter);
    factorBadge_->setMinimumHeight(28);

    auto* paceCol = new QVBoxLayout;
    paceCol->setSpacing(2);
    auto* paceTitle = new QLabel("Aangepast richttempo");
    paceTitle->setProperty("mutedText", true);
    paceCol->addWidget(paceTitle);
    paceCol->addWidget(adjustedPaceLbl_);

    auto* finishCol = new QVBoxLayout;
    finishCol->setSpacing(2);
    auto* finishTitle = new QLabel("Verwachte eindtijd");
    finishTitle->setProperty("mutedText", true);
    finishCol->addWidget(finishTitle);
    finishCol->addWidget(finishTimeLbl_);
    finishCol->addWidget(deltaTimeLbl_);

    auto* metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(24);
    metricsRow->addLayout(paceCol);
    metricsRow->addLayout(finishCol);
    metricsRow->addStretch();
    metricsRow->addWidget(factorBadge_, 0, Qt::AlignTop);

    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);

    breakdownLbl_->setWordWrap(true);
    adviceLbl_->setWordWrap(true);
    adviceLbl_->setProperty("mutedText", true);

    auto* resultLayout = new QVBoxLayout;
    resultLayout->setSpacing(8);
    resultLayout->addLayout(metricsRow);
    resultLayout->addWidget(line);
    resultLayout->addWidget(breakdownLbl_);
    resultLayout->addWidget(adviceLbl_);
    QFrame* resultCard = GarminUiHelper::makeCard("Simulatie-uitkomst", resultLayout);
    resultCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    auto* mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);

    auto* topRow = new QHBoxLayout;
    topRow->setSpacing(16);
    topRow->addWidget(goalCard, 1, Qt::AlignTop);
    topRow->addWidget(condCard, 1, Qt::AlignTop);

    mainLayout->addLayout(topRow);
    mainLayout->addWidget(resultCard);
    mainLayout->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLayout);

    connect(btn5k_, &QPushButton::clicked, this, [this]() { applyPresetDistance(5.0, "5 km"); });
    connect(btn10k_, &QPushButton::clicked, this, [this]() { applyPresetDistance(10.0, "10 km"); });
    connect(btnHalf_, &QPushButton::clicked, this, [this]() { applyPresetDistance(21.0975, "Halve marathon"); });
    connect(btnMarathon_, &QPushButton::clicked, this, [this]() { applyPresetDistance(42.195, "Marathon"); });

    connect(distanceKm_, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, &RaceSimulatorTab::onDistanceChanged);

    auto onModeChanged = [this]() {
        const bool byPace = paceModeRadio_->isChecked();
        paceMin_->setEnabled(byPace);
        paceSec_->setEnabled(byPace);
        targetHours_->setEnabled(!byPace);
        targetMin_->setEnabled(!byPace);
        targetSec_->setEnabled(!byPace);

        const QString activeStyle =
            "QFrame { background-color: transparent; border: 1.5px solid #007cc3; border-radius: 8px; }";
        const QString inactiveStyle =
            "QFrame { background-color: transparent; border: none; }";

        paceBox_->setStyleSheet(byPace ? activeStyle : inactiveStyle);
        timeBox_->setStyleSheet(!byPace ? activeStyle : inactiveStyle);

        if (byPace) {
            const double paceSec = std::max(120.0, paceMin_->value() * 60.0 + paceSec_->value());
            syncTimeWidgetsFromPace(std::max(0.5, distanceKm_->value()), paceSec);
        } else {
            onTargetTimeEdited();
        }
        recalculate();
    };
    connect(paceModeRadio_, &QRadioButton::toggled, this, onModeChanged);
    connect(timeModeRadio_, &QRadioButton::toggled, this, onModeChanged);

    connect(paceMin_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::recalculate);
    connect(paceSec_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::recalculate);

    connect(targetHours_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::onTargetTimeEdited);
    connect(targetMin_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::onTargetTimeEdited);
    connect(targetSec_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::onTargetTimeEdited);

    connect(temperatureC_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &RaceSimulatorTab::recalculate);
    connect(windSpeedKmh_, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &RaceSimulatorTab::recalculate);
    connect(windModeCombo_, qOverload<int>(&QComboBox::currentIndexChanged), this, &RaceSimulatorTab::recalculate);
    connect(elevationGainM_, qOverload<int>(&QSpinBox::valueChanged), this, &RaceSimulatorTab::recalculate);

    updatePresetButtonStyles(btn10k_);
    onModeChanged();
    recalculate();
}

void RaceSimulatorTab::applyPresetDistance(double km, const QString& label) {
    activePresetLabel_ = label;

    QPushButton* activeBtn = nullptr;
    if (label == "5 km") activeBtn = btn5k_;
    else if (label == "10 km") activeBtn = btn10k_;
    else if (label == "Halve marathon") activeBtn = btnHalf_;
    else if (label == "Marathon") activeBtn = btnMarathon_;

    updatePresetButtonStyles(activeBtn);
    distanceKm_->setValue(km);
}

void RaceSimulatorTab::onDistanceChanged(double newKm) {
    const double oldDist = std::max(0.5, previousDistanceKm_);
    const double newDist = std::max(0.5, newKm);

    if (activePresetLabel_ == "5 km" && std::abs(newDist - 5.0) > 0.01) activePresetLabel_.clear();
    else if (activePresetLabel_ == "10 km" && std::abs(newDist - 10.0) > 0.01) activePresetLabel_.clear();
    else if (activePresetLabel_ == "Halve marathon" && std::abs(newDist - 21.0975) > 0.01) activePresetLabel_.clear();
    else if (activePresetLabel_ == "Marathon" && std::abs(newDist - 42.195) > 0.01) activePresetLabel_.clear();

    if (activePresetLabel_.isEmpty()) {
        updatePresetButtonStyles(nullptr);
    }

    if (timeModeRadio_->isChecked()) {
        const double currentTargetSec = readTargetTimeSeconds();
        const double currentPace = currentTargetSec / oldDist;
        const double scaledTotalSec = std::max(60.0, currentPace * newDist);

        const int totalInt = static_cast<int>(std::lround(scaledTotalSec));
        QSignalBlocker b1(targetHours_);
        QSignalBlocker b2(targetMin_);
        QSignalBlocker b3(targetSec_);
        targetHours_->setValue(std::clamp(totalInt / 3600, 0, 24));
        targetMin_->setValue((totalInt % 3600) / 60);
        targetSec_->setValue(totalInt % 60);
    }

    previousDistanceKm_ = newDist;
    recalculate();
}

void RaceSimulatorTab::onTargetTimeEdited() {
    if (!timeModeRadio_->isChecked()) {
        recalculate();
        return;
    }

    const double dist = std::max(0.5, distanceKm_->value());
    const double totalSec = readTargetTimeSeconds();
    const int paceTotal = static_cast<int>(std::lround(totalSec / dist));

    QSignalBlocker b1(paceMin_);
    QSignalBlocker b2(paceSec_);
    paceMin_->setValue(std::clamp(paceTotal / 60, 2, 20));
    paceSec_->setValue(std::clamp(paceTotal % 60, 0, 59));

    recalculate();
}

void RaceSimulatorTab::syncTimeWidgetsFromPace(double distanceKm, double paceSecPerKm) {
    const int totalSec = static_cast<int>(std::lround(paceSecPerKm * distanceKm));
    QSignalBlocker b1(targetHours_);
    QSignalBlocker b2(targetMin_);
    QSignalBlocker b3(targetSec_);
    targetHours_->setValue(std::clamp(totalSec / 3600, 0, 24));
    targetMin_->setValue((totalSec % 3600) / 60);
    targetSec_->setValue(totalSec % 60);
}

double RaceSimulatorTab::readTargetTimeSeconds() const {
    return std::max(
        60.0,
        targetHours_->value() * 3600.0 + targetMin_->value() * 60.0 + targetSec_->value());
}

void RaceSimulatorTab::updatePresetButtonStyles(QPushButton* activeBtn) {
    const QList<QPushButton*> buttons = {btn5k_, btn10k_, btnHalf_, btnMarathon_};
    for (QPushButton* btn : buttons) {
        const bool isActive = (btn == activeBtn);
        btn->setChecked(isActive);
        if (isActive) {
            btn->setStyleSheet(
                "QPushButton { background-color: #f0f9ff; color: #007cc3; border: 1.5px solid #007cc3; "
                "border-radius: 6px; padding: 6px 12px; font-weight: 700; font-size: 12px; }");
        } else {
            btn->setStyleSheet(
                "QPushButton { background-color: #f8fafc; color: #334155; border: 1px solid #cbd5e1; "
                "border-radius: 6px; padding: 6px 12px; font-weight: 600; font-size: 12px; }"
                "QPushButton:hover { border-color: #007cc3; color: #007cc3; }");
        }
    }
}

void RaceSimulatorTab::recalculate() {
    const double dist = std::max(0.5, distanceKm_->value());

    double basePace = 290.0;
    if (paceModeRadio_->isChecked()) {
        basePace = std::max(120.0, paceMin_->value() * 60.0 + paceSec_->value());
        syncTimeWidgetsFromPace(dist, basePace);
    } else {
        basePace = std::clamp(readTargetTimeSeconds() / dist, 120.0, 1200.0);
    }

    WindDirectionMode mode = WindDirectionMode::Calm;
    switch (windModeCombo_->currentIndex()) {
    case 1: mode = WindDirectionMode::Headwind; break;
    case 2: mode = WindDirectionMode::Crosswind; break;
    case 3: mode = WindDirectionMode::Tailwind; break;
    case 0:
    default: mode = WindDirectionMode::Calm; break;
    }

    RaceSimulationInput input;
    input.distanceKm = dist;
    input.basePaceSecPerKm = basePace;
    input.temperatureC = temperatureC_->value();
    input.windSpeedKmh = windSpeedKmh_->value();
    input.windMode = mode;
    input.elevationGainM = elevationGainM_->value();

    const RaceSimulationResult res = RaceSimulatorEngine::simulate(input);

    const QString distLabel = activePresetLabel_.isEmpty()
                                  ? QString("%1 km").arg(dist, 0, 'f', 2)
                                  : QString("%1 (%2 km)").arg(activePresetLabel_).arg(dist, 0, 'f', 2);

    basePaceSummary_->setText(
        QString("Basisdoel voor %1: tempo %2 / eindtijd %3")
            .arg(distLabel)
            .arg(RaceSimulatorEngine::formatPaceMinSec(basePace))
            .arg(RaceSimulatorEngine::formatDurationHms(res.baselineTotalSeconds)));

    adjustedPaceLbl_->setText(RaceSimulatorEngine::formatPaceMinSec(res.adjustedPaceSecPerKm));
    finishTimeLbl_->setText(RaceSimulatorEngine::formatDurationHms(res.estimatedTotalSeconds));
    deltaTimeLbl_->setText(RaceSimulatorEngine::formatSignedSeconds(res.estimatedTotalSeconds - res.baselineTotalSeconds));

    factorBadge_->setText(QString("●  Meeste invloed: %1").arg(res.dominantFactor));
    if (res.dominantFactor == "Warmte" || res.dominantFactor == "Wind") {
        GarminUiHelper::setBadgeTone(factorBadge_, GarminUiHelper::BadgeTone::Warning);
    } else if (res.dominantFactor == "Klimwerk") {
        GarminUiHelper::setBadgeTone(factorBadge_, GarminUiHelper::BadgeTone::Info);
    } else {
        GarminUiHelper::setBadgeTone(factorBadge_, GarminUiHelper::BadgeTone::Neutral);
    }

    breakdownLbl_->setText(
        QString("Opbouw tijdsverandering — Warmte: %1  |  Wind: %2  |  Hoogtemeters: %3")
            .arg(RaceSimulatorEngine::formatSignedSeconds(res.heatDelaySeconds),
                 RaceSimulatorEngine::formatSignedSeconds(res.windDelaySeconds),
                 RaceSimulatorEngine::formatSignedSeconds(res.elevationDelaySeconds)));

    adviceLbl_->setText(res.adviceText);
}

} // namespace endurancehub