#include "ui/TodayTab.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListView>
#include <QPainter>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "engines/ReadinessEngine.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"
#include "ui/ReadinessGauge.h"

namespace endurancehub {

class SyncMetricBar : public QWidget {
public:
    SyncMetricBar(int minVal, int maxVal, int initialVal, QWidget* parent = nullptr)
        : QWidget(parent), minVal_(minVal), maxVal_(maxVal), value_(initialVal) {
        setFixedHeight(8);
    }

    void setValue(int val) {
        value_ = qBound(minVal_, val, maxVal_);
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal h = height();
        const qreal radius = h * 0.5;

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#e2e8f0"));
        p.drawRoundedRect(QRectF(0, 0, width(), h), radius, radius);

        const int span = qMax(1, maxVal_ - minVal_);
        const qreal ratio = static_cast<qreal>(value_ - minVal_) / static_cast<qreal>(span);
        const qreal fillW = qBound(0.0, ratio * width(), static_cast<qreal>(width()));

        if (fillW > 0.5) {
            p.setBrush(QColor("#007cc3"));
            p.drawRoundedRect(QRectF(0, 0, fillW, h), radius, radius);
        }
    }

private:
    int minVal_;
    int maxVal_;
    int value_;
};

class ReadinessTrendChart : public QWidget {
public:
    explicit ReadinessTrendChart(QWidget* parent = nullptr)
        : QWidget(parent), readiness_(76), bodyBattery_(70), sleepScore_(70), soreness_(1) {
        setMinimumHeight(140);
        setMaximumHeight(165);
    }

    void setMetrics(int readiness, int bodyBattery, int sleepScore, int soreness) {
        readiness_ = qBound(0, readiness, 100);
        bodyBattery_ = qBound(0, bodyBattery, 100);
        sleepScore_ = qBound(0, sleepScore, 100);
        soreness_ = qBound(1, soreness, 5);
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int sorenessScore = qBound(0, (6 - soreness_) * 20, 100);
        const struct BarItem {
            QString label;
            int value;
            QColor color;
        } items[4] = {
            {"Readiness", readiness_, QColor("#16a34a")},
            {"Body Battery", bodyBattery_, QColor("#007cc3")},
            {"Slaapscore", sleepScore_, QColor("#2563eb")},
            {"Spierherstel", sorenessScore, QColor("#0ea5e9")}
        };

        const int leftPad = 12;
        const int rightPad = 12;
        const int topPad = 12;
        const int bottomPad = 28;
        const int plotW = qMax(40, width() - leftPad - rightPad);
        const int plotH = qMax(40, height() - topPad - bottomPad);

        // Subtiele horizontale gridlijnen
        p.setPen(QPen(QColor("#e2e8f0"), 1.0));
        for (int pct : {0, 50, 100}) {
            const int y = topPad + plotH - (pct * plotH) / 100;
            p.drawLine(leftPad, y, leftPad + plotW, y);
        }

        const int gap = 18;
        const int barW = qMax(24, (plotW - gap * 3) / 4);
        const int totalBarsW = barW * 4 + gap * 3;
        const int startX = leftPad + qMax(0, (plotW - totalBarsW) / 2);

        for (int i = 0; i < 4; ++i) {
            const int x = startX + i * (barW + gap);
            const int barH = qMax(6, (items[i].value * plotH) / 100);
            const int y = topPad + plotH - barH;

            p.setPen(Qt::NoPen);
            p.setBrush(items[i].color);
            p.drawRoundedRect(QRectF(x, y, barW, barH), 6, 6);

            p.setPen(QColor("#0f172a"));
            QFont valFont = font();
            valFont.setPointSize(8);
            valFont.setBold(true);
            p.setFont(valFont);
            p.drawText(QRectF(x - 4, y - 16, barW + 8, 14), Qt::AlignCenter, QString::number(items[i].value));

            p.setPen(QColor("#475569"));
            QFont lblFont = font();
            lblFont.setPointSize(8);
            p.setFont(lblFont);
            p.drawText(QRectF(x - 10, topPad + plotH + 6, barW + 20, 18), Qt::AlignCenter, items[i].label);
        }
    }

private:
    int readiness_;
    int bodyBattery_;
    int sleepScore_;
    int soreness_;
};

namespace {

QFrame* makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("class", "card");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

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
    s->setSingleStep(1);
    s->setPageStep(5);
    return s;
}

QComboBox* makeCleanCombo(const QStringList& items) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setMinimumWidth(190);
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

void styleCleanSpinBox(QSpinBox* sb) {
    sb->setMinimumHeight(36);
    sb->setMinimumWidth(120);
    sb->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    sb->setStyleSheet(
        "QSpinBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 34px 6px 12px; font-size: 13px; }"
        "QSpinBox:hover { border-color: #007cc3; }"
        "QSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0; "
        "border-top-right-radius: 6px; background-color: #f8fafc; }"
        "QSpinBox::up-button:hover { background-color: #e0f2fe; }"
        "QSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; "
        "border-bottom-right-radius: 6px; background-color: #f8fafc; }"
        "QSpinBox::down-button:hover { background-color: #e0f2fe; }");
}

} // namespace

TodayTab::TodayTab(QWidget* parent)
    : QWidget(parent),
    gauge_(new ReadinessGauge),
    gaugeSummary_(new QLabel),
    bodyBattery_(makeSlider(0, 100, 70)),
    sleepScore_(makeSlider(0, 100, 70)),
    soreness_(makeSlider(1, 5, 1)),
    bodyBatteryBar_(new SyncMetricBar(0, 100, 70)),
    sleepScoreBar_(new SyncMetricBar(0, 100, 70)),
    sorenessBar_(new SyncMetricBar(1, 5, 1)),
    bodyBatteryValue_(new QLabel("70 / 100")),
    sleepScoreValue_(new QLabel("70 / 100")),
    sorenessValue_(new QLabel("1 / 5")),
    firstType_(makeCleanCombo({"Interval", "LSD", "Duurloop + strides", "Tempoduurloop", "Recuperatietraining"})),
    secondType_(makeCleanCombo({"Duurloop + strides", "Interval", "LSD", "Tempoduurloop", "Recuperatietraining"})),
    gapHours_(new QSpinBox),
    verdictBadge_(new QLabel("...")),
    result_(new QLabel("...")) {
    gapHours_->setRange(0, 72);
    gapHours_->setValue(24);
    gapHours_->setSuffix(" u");
    styleCleanSpinBox(gapHours_);

    // 1. Bovenaan: Training Readiness & Herstel + overzichtsgrafiek
    gaugeSummary_->setAlignment(Qt::AlignCenter);
    gaugeSummary_->setWordWrap(true);
    gaugeSummary_->setProperty("class", "muted");

    auto* gaugeCol = new QVBoxLayout;
    gaugeCol->addWidget(gauge_, 0, Qt::AlignCenter);
    gaugeCol->addWidget(gaugeSummary_);

    auto* recCol = new QVBoxLayout;
    recCol->setSpacing(12);
    auto addMetricRow = [&](const QString& lbl, QSlider* sl, SyncMetricBar* bar, QLabel* valLbl) {
        auto* box = new QVBoxLayout;
        box->setSpacing(5);
        auto* r = new QHBoxLayout;
        auto* nameLbl = new QLabel(lbl);
        nameLbl->setMinimumWidth(115);
        r->addWidget(nameLbl, 0);
        r->addWidget(sl, 1);
        valLbl->setMinimumWidth(78);
        valLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        r->addWidget(valLbl);
        box->addLayout(r);
        box->addWidget(bar);
        recCol->addLayout(box);
    };
    addMetricRow("Body Battery", bodyBattery_, bodyBatteryBar_, bodyBatteryValue_);
    addMetricRow("Sleep score", sleepScore_, sleepScoreBar_, sleepScoreValue_);
    addMetricRow("Muscle soreness", soreness_, sorenessBar_, sorenessValue_);

    auto* chartCol = new QVBoxLayout;
    auto* chartTitle = new QLabel("HERSTEL- & GEREEDHEIDSPROFIEL");
    chartTitle->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b;");
    auto* trendChart = new ReadinessTrendChart;
    chartCol->addWidget(chartTitle);
    chartCol->addWidget(trendChart);

    auto* readinessTopRow = new QHBoxLayout;
    readinessTopRow->setSpacing(20);
    readinessTopRow->addLayout(gaugeCol, 1);
    readinessTopRow->addLayout(recCol, 2);

    auto* readinessCardLayout = new QVBoxLayout;
    readinessCardLayout->setSpacing(16);
    readinessCardLayout->addLayout(readinessTopRow);
    readinessCardLayout->addLayout(chartCol);
    QFrame* readinessCard = makeCard("Training Readiness & Herstel", readinessCardLayout);

    // 2. Daaronder: Back-to-Back Evaluatie
    auto* b2bRow1 = new QHBoxLayout;
    b2bRow1->setSpacing(14);
    b2bRow1->addWidget(new QLabel("Sessie 1:"));
    b2bRow1->addWidget(firstType_);
    b2bRow1->addSpacing(12);
    b2bRow1->addWidget(new QLabel("Sessie 2:"));
    b2bRow1->addWidget(secondType_);
    b2bRow1->addSpacing(12);
    b2bRow1->addWidget(new QLabel("Rust ertussen:"));
    b2bRow1->addWidget(gapHours_);
    b2bRow1->addStretch();

    verdictBadge_->setAlignment(Qt::AlignCenter);
    verdictBadge_->setMinimumWidth(140);
    result_->setWordWrap(true);

    auto* verdictRow = new QHBoxLayout;
    verdictRow->setSpacing(14);
    verdictRow->addWidget(verdictBadge_, 0, Qt::AlignTop);
    verdictRow->addWidget(result_, 1);

    auto* b2bLayout = new QVBoxLayout;
    b2bLayout->setSpacing(14);
    b2bLayout->addLayout(b2bRow1);
    b2bLayout->addLayout(verdictRow);
    QFrame* b2bCard = makeCard("Back-to-Back Evaluatie", b2bLayout);

    auto* scrollContainer = new QWidget;
    auto* mainLayout = new QVBoxLayout(scrollContainer);
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);
    mainLayout->addWidget(readinessCard);
    mainLayout->addWidget(b2bCard);
    mainLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContainer);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(scrollArea);

    auto syncAll = [this, trendChart]() {
        updateValueLabels();
        recalculate();
        trendChart->setMetrics(gauge_->score(), bodyBattery_->value(), sleepScore_->value(), soreness_->value());
    };

    connect(bodyBattery_, &QSlider::valueChanged, this, syncAll);
    connect(sleepScore_, &QSlider::valueChanged, this, syncAll);
    connect(soreness_, &QSlider::valueChanged, this, syncAll);
    connect(firstType_, qOverload<int>(&QComboBox::currentIndexChanged), this, syncAll);
    connect(secondType_, qOverload<int>(&QComboBox::currentIndexChanged), this, syncAll);
    connect(gapHours_, qOverload<int>(&QSpinBox::valueChanged), this, syncAll);

    syncAll();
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

void TodayTab::recalculate() {
    auto firstWorkout = std::make_unique<IntervalWorkout>(firstType_->currentText().toStdString());
    firstWorkout->addStep(WorkoutStep(StepType::Warmup, 12.0, 1, 1));
    firstWorkout->addStep(WorkoutStep(StepType::Work, 24.0, 4, 1));
    firstWorkout->addStep(WorkoutStep(StepType::Cooldown, 10.0, 1, 1));

    auto secondWorkout = std::make_unique<LsdWorkout>(secondType_->currentText().toStdString());
    secondWorkout->addStep(WorkoutStep(StepType::Steady, 45.0, 2, 1));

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
        engine.evaluateDoubleSession(*firstWorkout, *secondWorkout, gapHours_->value(), snap);

    if (advice.verdict == Verdict::Good) {
        verdictBadge_->setText("GOOD");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #166534; color: #dcfce7; font-weight: bold; padding: 7px 14px; border-radius: 7px; }");
    } else if (advice.verdict == Verdict::Caution) {
        verdictBadge_->setText("CAUTION");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #854d0e; color: #fef9c3; font-weight: bold; padding: 7px 14px; border-radius: 7px; }");
    } else {
        verdictBadge_->setText("NOT ADVISED");
        verdictBadge_->setStyleSheet(
            "QLabel { background-color: #991b1b; color: #fee2e2; font-weight: bold; padding: 7px 14px; border-radius: 7px; }");
    }

    result_->setText(QString::fromStdString(advice.reason));
}

} // namespace endurancehub