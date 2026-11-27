#include "ui/TodayTab.h"

#include <QFormLayout>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>

#include "engines/ReadinessEngine.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"

namespace endurancehub {

namespace {
QSlider* makeSlider(int min, int max, int value) {
    auto* s = new QSlider(Qt::Horizontal);
    s->setRange(min, max);
    s->setValue(value);
    return s;
}
}

TodayTab::TodayTab(QWidget* parent)
    : QWidget(parent),
      gapHours_(new QSpinBox),
      bodyBattery_(makeSlider(0, 100, 70)),
      sleepScore_(makeSlider(0, 100, 70)),
      soreness_(makeSlider(1, 5, 1)),
      result_(new QLabel("...")) {
    gapHours_->setRange(0, 72);
    gapHours_->setValue(24);
    gapHours_->setSuffix(" h");
    result_->setWordWrap(true);

    auto* form = new QFormLayout;
    form->addRow("Hours between sessions", gapHours_);
    form->addRow("Body Battery", bodyBattery_);
    form->addRow("Sleep score", sleepScore_);
    form->addRow("Muscle soreness (1-5)", soreness_);
    form->addRow("Advice", result_);
    setLayout(form);

    connect(gapHours_, qOverload<int>(&QSpinBox::valueChanged), this, &TodayTab::recalculate);
    connect(bodyBattery_, &QSlider::valueChanged, this, &TodayTab::recalculate);
    connect(sleepScore_, &QSlider::valueChanged, this, &TodayTab::recalculate);
    connect(soreness_, &QSlider::valueChanged, this, &TodayTab::recalculate);
    recalculate();
}

void TodayTab::recalculate() {
    // Hard-coded demo workouts; later these come from the workout editor tab
    IntervalWorkout intervals("6x4min threshold");
    intervals.addStep(WorkoutStep(StepType::Warmup, 15));
    intervals.addStep(WorkoutStep(StepType::Work, 4, 4, 6));
    intervals.addStep(WorkoutStep(StepType::Recovery, 2, 1, 5));
    intervals.addStep(WorkoutStep(StepType::Cooldown, 10));

    LsdWorkout lsd("easy long run");
    lsd.addStep(WorkoutStep(StepType::Steady, 120, 2, 1));

    RecoverySnapshot snap;
    snap.bodyBattery = static_cast<std::uint8_t>(bodyBattery_->value());
    snap.sleepScore = static_cast<std::uint8_t>(sleepScore_->value());
    snap.soreness = static_cast<std::uint8_t>(soreness_->value());

    const ReadinessEngine engine;
    const DoubleSessionAdvice advice = engine.evaluateDoubleSession(intervals, lsd, gapHours_->value(), snap);

    const char* label = advice.verdict == Verdict::Good ? "GOOD" :
                        advice.verdict == Verdict::Caution ? "CAUTION" : "NOT ADVISED";
    result_->setText(QString("%1: %2").arg(label, QString::fromStdString(advice.reason)));
}

} // namespace endurancehub
