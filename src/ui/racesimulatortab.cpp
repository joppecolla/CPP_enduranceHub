#include "ui/racesimulatortab.h"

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

#include <QFileInfo>
#include <exception>
#include <vector>

#include "engines/PerformanceModel.h"
#include "models/gearprmodels.h"
#include "engines/WeatherSurface.h"
#include "ui/garminUiHelper.h"
#include "ui/surfacewidget3d.h"

namespace endurancehub {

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
    adviceLbl_(new QLabel),
    surface3D_(new SurfaceWidget3D),
    surfaceInfoLbl_(new QLabel),
    predictBtn_(GarminUiHelper::makeSecondaryButton("Bereken doeltempo uit mijn records")),
    predictInfoLbl_(new QLabel) {
    for (QPushButton* b : {btn5k_, btn10k_, btnHalf_, btnMarathon_}) {
        b->setCheckable(true);
        b->setProperty("presetBtn", true);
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
    paceInner->addWidget(paceLbl);
    paceInner->addWidget(paceMin_);
    paceInner->addWidget(paceSec_);
    paceInner->addStretch();
    paceBox_->setProperty("goalBox", true);
    paceBox_->setLayout(paceInner);
    paceBox_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto* timeInner = new QHBoxLayout;
    timeInner->setContentsMargins(10, 6, 10, 6);
    timeInner->setSpacing(8);
    auto* timeLbl = GarminUiHelper::makeSectionLabel("Doeltijd:", 85);
    timeInner->addWidget(timeLbl);
    timeInner->addWidget(targetHours_);
    timeInner->addWidget(targetMin_);
    timeInner->addWidget(targetSec_);
    timeInner->addStretch();
    timeBox_->setProperty("goalBox", true);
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

    predictInfoLbl_->setWordWrap(true);
    predictInfoLbl_->setProperty("mutedText", true);
    predictInfoLbl_->setText("Gebruikt je persoonlijke records (tab Uitrusting & PR's) voor de gekozen afstand: "
                             "met één record Riegel, met twee of meer korte records het Critical Speed-model.");
    auto* predictLayout = new QVBoxLayout;
    predictLayout->setSpacing(8);
    predictLayout->addWidget(predictBtn_, 0, Qt::AlignLeft);
    predictLayout->addWidget(predictInfoLbl_);
    QFrame* predictCard = GarminUiHelper::makeCard("Voorspel uit je records", predictLayout);
    predictCard->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    surfaceInfoLbl_->setWordWrap(true);
    surfaceInfoLbl_->setProperty("mutedText", true);
    auto* surfaceHint = new QLabel(
        "Hoogte = verwachte eindtijd, bij wind recht tegen. Blauw is snel, rood is traag; het donkere bolletje is je huidige "
        "instelling. Op de vloer loopt de <b><span style='color:#d97706'>oranje rand</span></b> langs de temperatuur (-5 tot 40 °C) en de "
        "<b><span style='color:#7c3aed'>paarse rand</span></b> langs de wind (0 tot 40 km/u). Sleep om te draaien, scroll om te zoomen, "
        "dubbelklik om terug te zetten.");
    surfaceHint->setWordWrap(true);
    surfaceHint->setProperty("mutedText", true);
    auto* surfaceLayout = new QVBoxLayout;
    surfaceLayout->setSpacing(8);
    surfaceLayout->addWidget(surfaceHint);
    surfaceLayout->addWidget(surface3D_, 1);
    surfaceLayout->addWidget(surfaceInfoLbl_);
    surface3D_->setMinimumHeight(340);
    QFrame* surfaceCard = GarminUiHelper::makeCard("3D-weeroppervlak: temperatuur en wind", surfaceLayout);

    auto* mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);

    auto* topRow = new QHBoxLayout;
    topRow->setSpacing(16);
    topRow->addWidget(goalCard, 1, Qt::AlignTop);
    topRow->addWidget(condCard, 1, Qt::AlignTop);

    mainLayout->addLayout(topRow);
    mainLayout->addWidget(predictCard);
    mainLayout->addWidget(resultCard);
    mainLayout->addWidget(surfaceCard);
    mainLayout->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLayout);

    connect(predictBtn_, &QPushButton::clicked, this, &RaceSimulatorTab::predictFromRecords);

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

        // De blauwe rand van het actieve vak staat in appStyleSheet() (QFrame[goalBox="true"][tone="active"])
        GarminUiHelper::setTone(paceBox_, byPace ? "active" : "");
        GarminUiHelper::setTone(timeBox_, !byPace ? "active" : "");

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

// Leest de persoonlijke records, laat PerformanceModel (Eigen, Riegel) de tijd op de gekozen afstand voorspellen en
// vult daarmee het doeltempo in. Het bestand wordt bij elke klik opnieuw gelezen, zodat nieuwe records meteen tellen.
void RaceSimulatorTab::predictFromRecords() {
    const QString path = GearPrStorage::projectDataFilePath();
    if (!QFileInfo::exists(path)) {
        predictInfoLbl_->setText("Nog geen persoonlijke records gevonden. Voeg er een toe in de tab Uitrusting & PR's.");
        return;
    }

    try {
        Repository<RunningShoe> shoes;
        Repository<PersonalRecord> prs;
        GearPrStorage::loadFromFile(path, shoes, prs);

        std::vector<PerformanceRecord> records;
        for (const PersonalRecord& pr : prs.all()) {
            const double km = PerformanceModel::distanceKmFromLabel(pr.name());
            if (km > 0.0 && pr.totalSeconds() > 0) {
                records.push_back({km, static_cast<double>(pr.totalSeconds()), 1.0});
            }
        }
        if (records.empty()) {
            predictInfoLbl_->setText("Geen bruikbare records: een record heeft een afstand zoals \"5 km\" of \"Marathon\" nodig.");
            return;
        }

        const double distance = std::max(0.5, distanceKm_->value());
        const RacePrediction prediction = PerformanceModel::predictFromRecords(records, distance);

        const int paceTotal = static_cast<int>(std::lround(prediction.timeSec / distance));
        paceModeRadio_->setChecked(true);
        paceMin_->setValue(std::clamp(paceTotal / 60, 2, 20));
        paceSec_->setValue(std::clamp(paceTotal % 60, 0, 59));

        const int total = static_cast<int>(std::lround(prediction.timeSec));
        const QString time = QString("%1:%2:%3").arg(total / 3600).arg((total % 3600) / 60, 2, 10, QChar('0')).arg(total % 60, 2, 10, QChar('0'));
        if (prediction.model == PredictionModel::CriticalSpeed) {
            const int csPace = static_cast<int>(std::lround(1000.0 / prediction.fit.criticalSpeedMs));
            predictInfoLbl_->setText(QString("Critical Speed uit %1 records: voorspelde tijd %2. Kritisch tempo %3:%4 min/km, D' %5 m, R² %6.")
                                         .arg(prediction.recordsUsed).arg(time).arg(csPace / 60).arg(csPace % 60, 2, 10, QChar('0'))
                                         .arg(prediction.fit.anaerobicDistanceM, 0, 'f', 0).arg(prediction.fit.rSquared, 0, 'f', 3));
        } else {
            predictInfoLbl_->setText(QString("Riegel vanaf je record op %1 km: voorspelde tijd %2. "
                                             "Voor een nauwkeuriger model zijn twee records van hoogstens een uur nodig.")
                                         .arg(prediction.basisDistanceKm, 0, 'g', 5).arg(time));
        }
    } catch (const std::exception& e) {
        predictInfoLbl_->setText(QString("Voorspellen lukte niet: %1").arg(QString::fromUtf8(e.what())));
    }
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
        // De opmaak van de gekozen knop staat in appStyleSheet() (QPushButton[presetBtn="true"][tone="active"]).
        // setTone laat de knop opnieuw stylen, zodat de layout de dikkere rand en het vette lettertype meeneemt.
        btn->setChecked(isActive);
        GarminUiHelper::setTone(btn, isActive ? "active" : "");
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

    updateWeatherSurface(input);
}

// Rekent het oppervlak opnieuw uit voor de huidige afstand, het huidige tempo en de hoogtemeters, en zet het
// bolletje op de huidige temperatuur en windsnelheid. De tekenkant staat in SurfaceWidget3D.
void RaceSimulatorTab::updateWeatherSurface(const RaceSimulationInput& input) {
    constexpr double kTempMinC = -5.0;
    constexpr double kTempMaxC = 40.0;
    constexpr double kWindMinKmh = 0.0;
    constexpr double kWindMaxKmh = 40.0;
    const WeatherSurfaceGrid grid =
        WeatherSurface::compute(input, kTempMinC, kTempMaxC, kWindMinKmh, kWindMaxKmh, 31, 21);
    surface3D_->setSurface(grid, input.temperatureC, input.windSpeedKmh);
    const double mine = WeatherSurface::secondsAt(grid, input.temperatureC, input.windSpeedKmh);
    surfaceInfoLbl_->setText(
        QString("Jouw instelling bij wind recht tegen: %1, dat is %2 trager dan het snelste punt (%3).\n"
                "Snelst: %3 (koud en windstil)  |  Traagst: %4 (%5 °C en %6 km/u wind tegen)")
            .arg(RaceSimulatorEngine::formatDurationHms(mine),
                 RaceSimulatorEngine::formatDurationHms(std::max(0.0, mine - grid.minSeconds)),
                 RaceSimulatorEngine::formatDurationHms(grid.minSeconds),
                 RaceSimulatorEngine::formatDurationHms(grid.maxSeconds))
            .arg(kTempMaxC, 0, 'f', 0)
            .arg(kWindMaxKmh, 0, 'f', 0));
}

} // namespace endurancehub