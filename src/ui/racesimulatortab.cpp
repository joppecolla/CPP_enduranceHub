#include "ui/RaceSimulatorTab.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace endurancehub {

namespace {

QFrame* makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("class", "card");
    card->setStyleSheet(
        "QFrame.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("class", "cardTitle");
    title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b; letter-spacing: 0.5px;");
    outer->addWidget(title);
    outer->addLayout(contentLayout);
    return card;
}

QComboBox* makeCleanCombo(const QStringList& items) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setMinimumWidth(160);
    cb->setCursor(Qt::PointingHandCursor);
    cb->setStyleSheet(
        "QComboBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 32px 6px 12px; font-size: 13px; }"
        "QComboBox:hover { border-color: #007cc3; }"
        "QComboBox::drop-down { border: none; width: 28px; background: transparent; }"
        "QComboBox::down-arrow { width: 0px; height: 0px; border-left: 5px solid transparent; "
        "border-right: 5px solid transparent; border-top: 6px solid #475569; margin-right: 10px; }");
    return cb;
}

void styleCleanSpinBox(QAbstractSpinBox* sb, int minW = 105) {
    sb->setMinimumHeight(36);
    sb->setMinimumWidth(minW);
    sb->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    sb->setStyleSheet(
        "QAbstractSpinBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 34px 6px 12px; font-size: 13px; }"
        "QAbstractSpinBox:hover { border-color: #007cc3; }"
        "QAbstractSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0; "
        "border-top-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::up-button:hover { background-color: #e0f2fe; }"
        "QAbstractSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; "
        "border-bottom-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::down-button:hover { background-color: #e0f2fe; }");
}

QPushButton* makePresetButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    btn->setCheckable(true);
    return btn;
}

} // namespace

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
    btn5k_(makePresetButton("5 km")),
    btn10k_(makePresetButton("10 km")),
    btnHalf_(makePresetButton("Halve marathon")),
    btnMarathon_(makePresetButton("Marathon")),
    activePresetLabel_("10 km"),
    distanceKm_(new QDoubleSpinBox),
    previousDistanceKm_(10.0),
    paceModeRadio_(new QRadioButton("Doeltempo (min/km)")),
    timeModeRadio_(new QRadioButton("Doeltijd (u:mm:ss)")),
    paceMin_(new QSpinBox),
    paceSec_(new QSpinBox),
    targetHours_(new QSpinBox),
    targetMin_(new QSpinBox),
    targetSec_(new QSpinBox),
    temperatureC_(new QDoubleSpinBox),
    windSpeedKmh_(new QDoubleSpinBox),
    windModeCombo_(makeCleanCombo({"Geen / rustig", "Tegenwind", "Zijwind", "Meewind"})),
    elevationGainM_(new QSpinBox),
    basePaceSummary_(new QLabel),
    adjustedPaceLbl_(new QLabel),
    finishTimeLbl_(new QLabel),
    deltaTimeLbl_(new QLabel),
    factorBadge_(new QLabel),
    breakdownLbl_(new QLabel),
    adviceLbl_(new QLabel) {
    distanceKm_->setRange(0.5, 250.0);
    distanceKm_->setDecimals(2);
    distanceKm_->setSingleStep(0.5);
    distanceKm_->setValue(10.0);
    distanceKm_->setSuffix(" km");
    styleCleanSpinBox(distanceKm_, 125);

    paceModeRadio_->setChecked(true);
    auto* modeGroup = new QButtonGroup(this);
    modeGroup->addButton(paceModeRadio_);
    modeGroup->addButton(timeModeRadio_);

    paceMin_->setRange(2, 20);
    paceMin_->setValue(4);
    paceMin_->setSuffix(" min");
    styleCleanSpinBox(paceMin_, 95);

    paceSec_->setRange(0, 59);
    paceSec_->setValue(50);
    paceSec_->setSuffix(" s");
    styleCleanSpinBox(paceSec_, 90);

    targetHours_->setRange(0, 24);
    targetHours_->setValue(0);
    targetHours_->setSuffix(" u");
    styleCleanSpinBox(targetHours_, 85);

    targetMin_->setRange(0, 59);
    targetMin_->setValue(48);
    targetMin_->setSuffix(" m");
    styleCleanSpinBox(targetMin_, 85);

    targetSec_->setRange(0, 59);
    targetSec_->setValue(20);
    targetSec_->setSuffix(" s");
    styleCleanSpinBox(targetSec_, 85);

    temperatureC_->setRange(-15.0, 45.0);
    temperatureC_->setDecimals(1);
    temperatureC_->setSingleStep(1.0);
    temperatureC_->setValue(14.0);
    temperatureC_->setSuffix(" °C");
    styleCleanSpinBox(temperatureC_, 110);

    windSpeedKmh_->setRange(0.0, 90.0);
    windSpeedKmh_->setDecimals(1);
    windSpeedKmh_->setSingleStep(2.0);
    windSpeedKmh_->setValue(10.0);
    windSpeedKmh_->setSuffix(" km/u");
    styleCleanSpinBox(windSpeedKmh_, 115);
    windModeCombo_->setCurrentIndex(0);

    elevationGainM_->setRange(0, 10000);
    elevationGainM_->setSingleStep(25);
    elevationGainM_->setValue(50);
    elevationGainM_->setSuffix(" m");
    styleCleanSpinBox(elevationGainM_, 115);

    auto* presetRow = new QHBoxLayout;
    presetRow->setSpacing(8);
    presetRow->addWidget(btn5k_);
    presetRow->addWidget(btn10k_);
    presetRow->addWidget(btnHalf_);
    presetRow->addWidget(btnMarathon_);
    presetRow->addStretch();

    auto* distRow = new QHBoxLayout;
    distRow->setSpacing(10);
    auto* distLbl = new QLabel("Afstand:");
    distLbl->setMinimumWidth(90);
    distRow->addWidget(distLbl);
    distRow->addWidget(distanceKm_);
    distRow->addStretch();

    auto* modeRow = new QHBoxLayout;
    modeRow->setSpacing(16);
    modeRow->addWidget(paceModeRadio_);
    modeRow->addWidget(timeModeRadio_);
    modeRow->addStretch();

    auto* paceInputRow = new QHBoxLayout;
    paceInputRow->setSpacing(10);
    auto* paceLbl = new QLabel("Doeltempo:");
    paceLbl->setMinimumWidth(90);
    paceInputRow->addWidget(paceLbl);
    paceInputRow->addWidget(paceMin_);
    paceInputRow->addWidget(paceSec_);
    paceInputRow->addStretch();

    auto* timeInputRow = new QHBoxLayout;
    timeInputRow->setSpacing(10);
    auto* timeLbl = new QLabel("Doeltijd:");
    timeLbl->setMinimumWidth(90);
    timeInputRow->addWidget(timeLbl);
    timeInputRow->addWidget(targetHours_);
    timeInputRow->addWidget(targetMin_);
    timeInputRow->addWidget(targetSec_);
    timeInputRow->addStretch();

    basePaceSummary_->setStyleSheet("font-size: 12px; color: #64748b;");

    auto* goalLayout = new QVBoxLayout;
    goalLayout->setSpacing(10);
    goalLayout->addLayout(presetRow);
    goalLayout->addLayout(distRow);
    goalLayout->addLayout(modeRow);
    goalLayout->addLayout(paceInputRow);
    goalLayout->addLayout(timeInputRow);
    goalLayout->addWidget(basePaceSummary_);
    QFrame* goalCard = makeCard("Afstand & doelkeuze", goalLayout);

    auto* condGrid = new QGridLayout;
    condGrid->setHorizontalSpacing(14);
    condGrid->setVerticalSpacing(12);

    condGrid->addWidget(new QLabel("Temperatuur:"), 0, 0);
    condGrid->addWidget(temperatureC_, 0, 1);

    condGrid->addWidget(new QLabel("Hoogtemeters (D+):"), 0, 2);
    condGrid->addWidget(elevationGainM_, 0, 3);

    condGrid->addWidget(new QLabel("Windsnelheid:"), 1, 0);
    condGrid->addWidget(windSpeedKmh_, 1, 1);

    condGrid->addWidget(new QLabel("Windrichting:"), 1, 2);
    condGrid->addWidget(windModeCombo_, 1, 3);

    condGrid->setColumnStretch(4, 1);
    QFrame* condCard = makeCard("Weers- & parcoursinvloeden", condGrid);

    adjustedPaceLbl_->setStyleSheet("font-size: 28px; font-weight: 700; color: #0f172a;");
    finishTimeLbl_->setStyleSheet("font-size: 28px; font-weight: 700; color: #007cc3;");
    deltaTimeLbl_->setStyleSheet("font-size: 12px; font-weight: 600; color: #475569;");

    factorBadge_->setAlignment(Qt::AlignCenter);
    factorBadge_->setMinimumHeight(30);

    auto* paceCol = new QVBoxLayout;
    paceCol->setSpacing(2);
    auto* paceTitle = new QLabel("Aangepast richttempo");
    paceTitle->setStyleSheet("font-size: 11px; color: #64748b; font-weight: 600;");
    paceCol->addWidget(paceTitle);
    paceCol->addWidget(adjustedPaceLbl_);

    auto* finishCol = new QVBoxLayout;
    finishCol->setSpacing(2);
    auto* finishTitle = new QLabel("Verwachte eindtijd");
    finishTitle->setStyleSheet("font-size: 11px; color: #64748b; font-weight: 600;");
    finishCol->addWidget(finishTitle);
    finishCol->addWidget(finishTimeLbl_);
    finishCol->addWidget(deltaTimeLbl_);

    auto* metricsRow = new QHBoxLayout;
    metricsRow->setSpacing(28);
    metricsRow->addLayout(paceCol);
    metricsRow->addLayout(finishCol);
    metricsRow->addStretch();
    metricsRow->addWidget(factorBadge_, 0, Qt::AlignTop);

    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background-color: #e2e8f0; max-height: 1px; border: none;");

    breakdownLbl_->setWordWrap(true);
    breakdownLbl_->setStyleSheet("font-size: 12px; color: #334155;");

    adviceLbl_->setWordWrap(true);
    adviceLbl_->setStyleSheet("font-size: 12px; color: #64748b;");

    auto* resultLayout = new QVBoxLayout;
    resultLayout->setSpacing(12);
    resultLayout->addLayout(metricsRow);
    resultLayout->addWidget(line);
    resultLayout->addWidget(breakdownLbl_);
    resultLayout->addWidget(adviceLbl_);
    QFrame* resultCard = makeCard("Simulatie-uitkomst", resultLayout);

    auto* scrollContainer = new QWidget;
    auto* mainLayout = new QVBoxLayout(scrollContainer);
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);

    auto* topRow = new QHBoxLayout;
    topRow->setSpacing(18);
    topRow->addWidget(goalCard, 1);
    topRow->addWidget(condCard, 1);

    mainLayout->addLayout(topRow);
    mainLayout->addWidget(resultCard);
    mainLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContainer);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(scrollArea);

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
        // Behoud het huidige tempo en schaal de doeltijd mee met de nieuwe afstand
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
                "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
                "border-radius: 6px; padding: 6px 12px; font-weight: 600; font-size: 12px; }");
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
    if (res.dominantFactor == "Warmte") {
        factorBadge_->setStyleSheet(
            "QLabel { background-color: #fffbeb; color: #9a3412; border: 1px solid #fde68a; "
            "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }");
    } else if (res.dominantFactor == "Wind") {
        factorBadge_->setStyleSheet(
            "QLabel { background-color: #f0f9ff; color: #075985; border: 1px solid #bae6fd; "
            "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }");
    } else if (res.dominantFactor == "Klimwerk") {
        factorBadge_->setStyleSheet(
            "QLabel { background-color: #f8fafc; color: #0f172a; border: 1px solid #cbd5e1; "
            "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }");
    } else {
        factorBadge_->setStyleSheet(
            "QLabel { background-color: #f8fafc; color: #475569; border: 1px solid #e2e8f0; "
            "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }");
    }

    breakdownLbl_->setText(
        QString("Opbouw tijdsverandering — Warmte: %1  |  Wind: %2  |  Hoogtemeters: %3")
            .arg(RaceSimulatorEngine::formatSignedSeconds(res.heatDelaySeconds),
                 RaceSimulatorEngine::formatSignedSeconds(res.windDelaySeconds),
                 RaceSimulatorEngine::formatSignedSeconds(res.elevationDelaySeconds)));

    adviceLbl_->setText(res.adviceText);
}

} // namespace endurancehub