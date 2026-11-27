#include "ui/TodayTab.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QProgressBar>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>
#include <memory>

#include "engines/ReadinessEngine.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"
#include "ui/ReadinessGauge.h"

namespace endurancehub {

namespace {
QFrame* makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("class", "card");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(18, 16, 18, 16);
    outer->setSpacing(12);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("class", "cardTitle");
    outer->addWidget(title);
    outer->addLayout(contentLayout);
    return card;
}

QSlider* makeSlider(int min, int max, int value) {
    auto* s = new QSlider(Qt::Horizontal);
    s->setRange(min, max);
    s->setValue(value);
    return s;
}

QProgressBar* makeBar(int min, int max, int value) {
    auto* b = new QProgressBar;
    b->setRange(min, max);
    b->setValue(value);
    b->setTextVisible(false);
    b->setFixedHeight(7);
    return b;
}

QSpinBox* makeSpinBox(int min, int max, int value, const QString& suffix = QString()) {
    auto* sb = new QSpinBox;
    sb->setRange(min, max);
    sb->setValue(value);
    sb->setMaximumWidth(140);
    if (!suffix.isEmpty()) {
        sb->setSuffix(suffix);
    }
    return sb;
}

QComboBox* makeTypeCombo() {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems({"Interval", "LSD"});
    cb->setMaximumWidth(180);
    return cb;
}

std::unique_ptr<Workout> buildWorkoutFromUi(const QComboBox* typeBox,
                                            const QSpinBox* repsBox,
                                            const QSpinBox* stepMinBox,
                                            const QSpinBox* lsdMinBox) {
    const bool isInterval = (typeBox->currentIndex() == 0);
    if (isInterval) {
        const int reps = repsBox->value();
        const int workMin = stepMinBox->value();
        auto workout = std::make_unique<IntervalWorkout>("Custom interval session");
        workout->addStep(WorkoutStep(StepType::Warmup, 15.0));
        workout->addStep(WorkoutStep(StepType::Work,
                                     static_cast<double>(workMin),
                                     4,
                                     static_cast<std::uint8_t>(reps)));
        workout->addStep(WorkoutStep(StepType::Recovery,
                                     2.0,
                                     1,
                                     static_cast<std::uint8_t>(reps > 1 ? reps - 1 : 1)));
        workout->addStep(WorkoutStep(StepType::Cooldown, 10.0));
        return workout;
    }

    auto workout = std::make_unique<LsdWorkout>("Custom LSD session");
    workout->addStep(WorkoutStep(StepType::Steady, static_cast<double>(lsdMinBox->value()), 2, 1));
    return workout;
}
} // namespace

TodayTab::TodayTab(QWidget* parent)
    : QWidget(parent),
    gauge_(new ReadinessGauge),
    gaugeSummary_(new QLabel),
    gapHours_(makeSpinBox(0, 72, 24, " h")),
    bodyBattery_(makeSlider(0, 100, 70)),
    sleepScore_(makeSlider(0, 100, 70)),
    soreness_(makeSlider(1, 5, 1)),
    bodyBatteryBar_(makeBar(0, 100, 70)),
    sleepScoreBar_(makeBar(0, 100, 70)),
    sorenessBar_(makeBar(1, 5, 1)),
    bodyBatteryValue_(new QLabel("70 / 100")),
    sleepScoreValue_(new QLabel("70 / 100")),
    sorenessValue_(new QLabel("1 / 5")),
    firstType_(makeTypeCombo()),
    firstReps_(makeSpinBox(1, 20, 6)),
    firstStepMin_(makeSpinBox(1, 30, 4, " min")),
    firstLsdMin_(makeSpinBox(15, 240, 120, " min")),
    firstRepsLabel_(new QLabel("Interval reps")),
    firstStepMinLabel_(new QLabel("Work step duration")),
    firstLsdMinLabel_(new QLabel("LSD duration")),
    secondType_(makeTypeCombo()),
    secondReps_(makeSpinBox(1, 20, 5)),
    secondStepMin_(makeSpinBox(1, 30, 3, " min")),
    secondLsdMin_(makeSpinBox(15, 240, 90, " min")),
    secondRepsLabel_(new QLabel("Interval reps")),
    secondStepMinLabel_(new QLabel("Work step duration")),
    secondLsdMinLabel_(new QLabel("LSD duration")),
    verdictBadge_(new QLabel("...")),
    result_(new QLabel("...")) {
    secondType_->setCurrentIndex(1);

    gaugeSummary_->setAlignment(Qt::AlignCenter);
    gaugeSummary_->setWordWrap(true);
    gaugeSummary_->setProperty("class", "muted");

    auto* gaugeLayout = new QVBoxLayout;
    gaugeLayout->addWidget(gauge_, 0, Qt::AlignCenter);
    gaugeLayout->addWidget(gaugeSummary_);
    QFrame* gaugeCard = makeCard("Training Readiness", gaugeLayout);

    auto* recoveryForm = new QFormLayout;
    recoveryForm->setSpacing(10);

    auto addMetricRow = [&](const QString& labelText,
                            QSlider* slider,
                            QProgressBar* bar,
                            QLabel* valueLabel) {
        auto* stack = new QVBoxLayout;
        stack->setSpacing(4);
        auto* topRow = new QHBoxLayout;
        topRow->addWidget(slider, 1);
        valueLabel->setMinimumWidth(72);
        valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        topRow->addWidget(valueLabel);
        stack->addLayout(topRow);
        stack->addWidget(bar);
        recoveryForm->addRow(labelText, stack);
    };

    addMetricRow("Body Battery", bodyBattery_, bodyBatteryBar_, bodyBatteryValue_);
    addMetricRow("Sleep score", sleepScore_, sleepScoreBar_, sleepScoreValue_);
    addMetricRow("Muscle soreness", soreness_, sorenessBar_, sorenessValue_);
    QFrame* recoveryCard = makeCard("Recovery & Wellness", recoveryForm);

    auto* topGrid = new QHBoxLayout;
    topGrid->setSpacing(16);
    topGrid->addWidget(gaugeCard, 1);
    topGrid->addWidget(recoveryCard, 2);

    auto* sessionsForm = new QFormLayout;
    sessionsForm->setSpacing(10);
    sessionsForm->addRow("Hours between sessions", gapHours_);
    sessionsForm->addRow("Session 1 type", firstType_);
    sessionsForm->addRow(firstRepsLabel_, firstReps_);
    sessionsForm->addRow(firstStepMinLabel_, firstStepMin_);
    sessionsForm->addRow(firstLsdMinLabel_, firstLsdMin_);
    sessionsForm->addRow("Session 2 type", secondType_);
    sessionsForm->addRow(secondRepsLabel_, secondReps_);
    sessionsForm->addRow(secondStepMinLabel_, secondStepMin_);
    sessionsForm->addRow(secondLsdMinLabel_, secondLsdMin_);
    QFrame* sessionsCard = makeCard("Planned Back-to-Back Sessions", sessionsForm);

    verdictBadge_->setAlignment(Qt::AlignCenter);
    verdictBadge_->setMinimumWidth(145);
    result_->setWordWrap(true);

    auto* adviceRow = new QHBoxLayout;
    adviceRow->setSpacing(14);
    adviceRow->addWidget(verdictBadge_, 0, Qt::AlignTop);
    adviceRow->addWidget(result_, 1);
    QFrame* adviceCard = makeCard("Back-to-Back Assessment", adviceRow);

    auto* mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(16);
    mainLayout->addLayout(topGrid);
    mainLayout->addWidget(sessionsCard);
    mainLayout->addWidget(adviceCard);
    mainLayout->addStretch();
    setLayout(mainLayout);

    connect(gapHours_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(bodyBattery_, &QSlider::valueChanged, this, &TodayTab::updateValueLabels);
    connect(sleepScore_, &QSlider::valueChanged, this, &TodayTab::updateValueLabels);
    connect(soreness_, &QSlider::valueChanged, this, &TodayTab::updateValueLabels);
    connect(bodyBattery_, &QSlider::valueChanged, this, &TodayTab::recalculate);
    connect(sleepScore_, &QSlider::valueChanged, this, &TodayTab::recalculate);
    connect(soreness_, &QSlider::valueChanged, this, &TodayTab::recalculate);

    connect(firstType_, qOverload<int>(&QComboBox::currentIndexChanged), this, &TodayTab::updateSessionControls);
    connect(firstType_, qOverload<int>(&QComboBox::currentIndexChanged), this, &TodayTab::recalculate);
    connect(firstReps_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(firstStepMin_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(firstLsdMin_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);

    connect(secondType_, qOverload<int>(&QComboBox::currentIndexChanged), this, &TodayTab::updateSessionControls);
    connect(secondType_, qOverload<int>(&QComboBox::currentIndexChanged), this, &TodayTab::recalculate);
    connect(secondReps_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(secondStepMin_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(secondLsdMin_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);

    updateValueLabels();
    updateSessionControls();
    recalculate();
}

void TodayTab::updateValueLabels() {
    const int bb = bodyBattery_->value();
    const int sl = sleepScore_->value();
    const int so = soreness_->value();

    bodyBatteryValue_->setText(QString("%1 / 100").arg(bb));
    sleepScoreValue_->setText(QString("%1 / 100").arg(sl));
    sorenessValue_->setText(QString("%1 / 5").arg(so));

    bodyBatteryBar_->setValue(bb);
    sleepScoreBar_->setValue(sl);
    sorenessBar_->setValue(so);
}

void TodayTab::updateSessionControls() {
    const bool firstIsInterval = (firstType_->currentIndex() == 0);
    firstRepsLabel_->setVisible(firstIsInterval);
    firstReps_->setVisible(firstIsInterval);
    firstStepMinLabel_->setVisible(firstIsInterval);
    firstStepMin_->setVisible(firstIsInterval);
    firstLsdMinLabel_->setVisible(!firstIsInterval);
    firstLsdMin_->setVisible(!firstIsInterval);

    const bool secondIsInterval = (secondType_->currentIndex() == 0);
    secondRepsLabel_->setVisible(secondIsInterval);
    secondReps_->setVisible(secondIsInterval);
    secondStepMinLabel_->setVisible(secondIsInterval);
    secondStepMin_->setVisible(secondIsInterval);
    secondLsdMinLabel_->setVisible(!secondIsInterval);
    secondLsdMin_->setVisible(!secondIsInterval);
}

void TodayTab::recalculate() {
    const std::unique_ptr<Workout> first =
        buildWorkoutFromUi(firstType_, firstReps_, firstStepMin_, firstLsdMin_);
    const std::unique_ptr<Workout> second =
        buildWorkoutFromUi(secondType_, secondReps_, secondStepMin_, secondLsdMin_);

    RecoverySnapshot snap;
    snap.bodyBattery = static_cast<std::uint8_t>(bodyBattery_->value());
    snap.sleepScore = static_cast<std::uint8_t>(sleepScore_->value());
    snap.soreness = static_cast<std::uint8_t>(soreness_->value());

    const ReadinessEngine engine;
    const int readiness = static_cast<int>(std::lround(engine.readinessScore(snap)));
    gauge_->setScore(readiness);
    gaugeSummary_->setText(
        QString("Composite score from Body Battery (%1%), sleep (%2%) and leg soreness (%3/5)")
            .arg(snap.bodyBattery)
            .arg(snap.sleepScore)
            .arg(snap.soreness));

    const DoubleSessionAdvice advice =
        engine.evaluateDoubleSession(*first, *second, gapHours_->value(), snap);

    if (advice.verdict == Verdict::Good) {
        verdictBadge_->setText("GOOD");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #166534; color: #dcfce7; font-weight: bold; padding: 7px 12px; border-radius: 7px; }");
    } else if (advice.verdict == Verdict::Caution) {
        verdictBadge_->setText("CAUTION");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #854d0e; color: #fef9c3; font-weight: bold; padding: 7px 12px; border-radius: 7px; }");
    } else {
        verdictBadge_->setText("NOT ADVISED");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #991b1b; color: #fee2e2; font-weight: bold; padding: 7px 12px; border-radius: 7px; }");
    }

    result_->setText(QString::fromStdString(advice.reason));
}

} // namespace endurancehub