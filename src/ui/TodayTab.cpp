#include "ui/TodayTab.h"

#include <QComboBox>
#include <QDate>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListView>
#include <QMap>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include <QCoreApplication>

#include "engines/ReadinessEngine.h"
#include "models/IntervalWorkout.h"
#include "models/LsdWorkout.h"
#include "ui/ReadinessGauge.h"

namespace endurancehub {

struct SleepEntry {
    QDate date;
    int score;
    QString duration;
};

namespace {

QString sleepHistoryFilePath() {
    const QString dir = QStringLiteral("C:/CPP/project/EnduranceHub/EnduranceHub/data");
    QDir().mkpath(dir);
    return dir + "/sleep_history.csv";
}

bool hasTodaySleepEntry(SleepEntry& outEntry) {
    QFile file(sleepHistoryFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    const QString todayStr = QDate::currentDate().toString(Qt::ISODate);
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QStringList parts = in.readLine().split(';');
        if (parts.size() >= 3 && parts[0] == todayStr) {
            outEntry = {QDate::fromString(parts[0], Qt::ISODate), parts[1].toInt(), parts[2]};
            return true;
        }
    }
    return false;
}

void saveTodaySleepEntry(int score, const QString& duration) {
    QFile file(sleepHistoryFilePath());
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << QDate::currentDate().toString(Qt::ISODate) << ";"
            << score << ";" << duration << "\n";
    }
}

QList<SleepEntry> last7DaysSleep() {
    QMap<QDate, SleepEntry> map;
    QFile file(sleepHistoryFilePath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QStringList p = in.readLine().split(';');
            if (p.size() >= 3) {
                const QDate d = QDate::fromString(p[0], Qt::ISODate);
                if (d.isValid()) {
                    map[d] = {d, p[1].toInt(), p[2]};
                }
            }
        }
    }

    QList<SleepEntry> result;
    const QDate today = QDate::currentDate();
    for (int i = 6; i >= 0; --i) {
        const QDate d = today.addDays(-i);
        if (map.contains(d)) {
            result.append(map[d]);
        } else {
            result.append({d, 0, "-"});
        }
    }
    return result;
}

QString sleepQualityLabel(int score) {
    if (score >= 80) return "Uitstekend";
    if (score >= 65) return "Redelijk";
    if (score >= 50) return "Matig";
    return "Slecht";
}

class SleepPromptDialog : public QDialog {
public:
    explicit SleepPromptDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Slaapscore van vandaag");
        setModal(true);
        setFixedWidth(340);
        setStyleSheet(
            "QDialog { background-color: #ffffff; border-radius: 12px; }"
            "QLabel { color: #0f172a; }"
            "QSpinBox, QLineEdit { padding: 7px 10px; border: 1px solid #cbd5e1; "
            "border-radius: 6px; background-color: #f8fafc; color: #0f172a; font-size: 13px; }"
            "QPushButton { background-color: #007cc3; color: #ffffff; border: none; "
            "border-radius: 6px; padding: 9px 14px; font-weight: bold; font-size: 13px; }"
            "QPushButton:hover { background-color: #00629b; }");

        auto* layout = new QVBoxLayout(this);
        layout->setSpacing(10);
        layout->setContentsMargins(18, 18, 18, 18);

        auto* title = new QLabel("Dagelijkse slaapscore invullen");
        title->setStyleSheet("font-size: 16px; font-weight: 700;");
        layout->addWidget(title);

        auto* info = new QLabel("Wordt opgeslagen in je weekgrafiek en blijft vast tot morgen.");
        info->setWordWrap(true);
        info->setStyleSheet("color: #64748b; font-size: 12px;");
        layout->addWidget(info);

        layout->addWidget(new QLabel("Slaapscore (0 - 100):"));
        scoreSpin_ = new QSpinBox(this);
        scoreSpin_->setRange(0, 100);
        scoreSpin_->setValue(76);
        layout->addWidget(scoreSpin_);

        layout->addWidget(new QLabel("Slaapduur (bv. 7u 17m):"));
        durationEdit_ = new QLineEdit("7u 30m", this);
        layout->addWidget(durationEdit_);

        auto* saveBtn = new QPushButton("Opslaan & vastzetten", this);
        connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
        layout->addWidget(saveBtn);
    }

    int score() const { return scoreSpin_->value(); }
    QString duration() const {
        const QString t = durationEdit_->text().trimmed();
        return t.isEmpty() ? "7u 00m" : t;
    }

private:
    QSpinBox* scoreSpin_;
    QLineEdit* durationEdit_;
};

class WeeklySleepBars : public QWidget {
public:
    explicit WeeklySleepBars(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumHeight(92);
        setMaximumHeight(110);
    }

    void setEntries(const QList<SleepEntry>& entries) {
        entries_ = entries;
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        if (entries_.isEmpty()) {
            return;
        }

        const int count = entries_.size();
        const int bottomH = 18;
        const int topPad = 14;
        const int barAreaH = qMax(20, height() - bottomH - topPad);
        const double colW = static_cast<double>(width()) / count;
        const int barW = qMin(22, static_cast<int>(colW * 0.48));

        p.setPen(QPen(QColor("#e2e8f0"), 1.0));
        p.drawLine(0, topPad + barAreaH, width(), topPad + barAreaH);

        const QStringList dayLetters = {"", "M", "D", "W", "D", "V", "Z", "Z"};

        for (int i = 0; i < count; ++i) {
            const auto& e = entries_[i];
            const int cx = static_cast<int>((i + 0.5) * colW);

            if (e.score > 0) {
                const int barH = qMax(4, (e.score * barAreaH) / 100);
                const int x = cx - barW / 2;
                const int y = topPad + barAreaH - barH;

                p.setPen(Qt::NoPen);
                p.setBrush(i == count - 1 ? QColor("#007cc3") : QColor("#60a5fa"));
                p.drawRoundedRect(QRectF(x, y, barW, barH), 4, 4);

                p.setPen(QColor("#334155"));
                QFont vf = font();
                vf.setPointSize(8);
                vf.setBold(true);
                p.setFont(vf);
                p.drawText(QRectF(cx - 14, y - 14, 28, 13), Qt::AlignCenter, QString::number(e.score));
            }

            p.setPen(i == count - 1 ? QColor("#0f172a") : QColor("#64748b"));
            QFont df = font();
            df.setPointSize(8);
            df.setBold(i == count - 1);
            p.setFont(df);
            const QString letter = e.date.isValid() ? dayLetters[e.date.dayOfWeek()] : "-";
            p.drawText(QRectF(cx - 12, topPad + barAreaH + 2, 24, bottomH), Qt::AlignCenter, letter);
        }
    }

private:
    QList<SleepEntry> entries_;
};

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

class SlaapscoreCard : public QFrame {
public:
    explicit SlaapscoreCard(QWidget* parent = nullptr) : QFrame(parent) {
        setStyleSheet(
            "SlaapscoreCard { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 14, 16, 12);
        layout->setSpacing(8);

        auto* title = new QLabel("SLAAPSCORE  (VASTGEZET)");
        title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b;");
        layout->addWidget(title);

        auto* row = new QHBoxLayout;
        row->setSpacing(18);

        scoreLbl_ = new QLabel("--");
        scoreLbl_->setStyleSheet("font-size: 32px; font-weight: 600; color: #0f172a;");
        row->addWidget(scoreLbl_);

        auto* qualCol = new QVBoxLayout;
        qualCol->setSpacing(0);
        qualLbl_ = new QLabel("-");
        qualLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #0f172a;");
        auto* qualSub = new QLabel("Kwaliteit");
        qualSub->setStyleSheet("font-size: 11px; color: #64748b;");
        qualCol->addWidget(qualLbl_);
        qualCol->addWidget(qualSub);
        row->addLayout(qualCol);

        auto* durCol = new QVBoxLayout;
        durCol->setSpacing(0);
        durLbl_ = new QLabel("-");
        durLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #0f172a;");
        auto* durSub = new QLabel("Tijdsduur");
        durSub->setStyleSheet("font-size: 11px; color: #64748b;");
        durCol->addWidget(durLbl_);
        durCol->addWidget(durSub);
        row->addLayout(durCol);

        row->addStretch();
        layout->addLayout(row);

        bars_ = new WeeklySleepBars(this);
        layout->addWidget(bars_);
    }

    void updateData(int score, const QString& duration, const QList<SleepEntry>& weekData) {
        scoreLbl_->setText(QString::number(score));
        qualLbl_->setText(sleepQualityLabel(score));
        durLbl_->setText(duration);
        bars_->setEntries(weekData);
    }

private:
    QLabel* scoreLbl_;
    QLabel* qualLbl_;
    QLabel* durLbl_;
    WeeklySleepBars* bars_;
};

class BodyBatteryCard : public QFrame {
public:
    explicit BodyBatteryCard(QWidget* parent = nullptr) : QFrame(parent) {
        setStyleSheet(
            "BodyBatteryCard { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 14, 16, 12);
        layout->setSpacing(8);

        auto* topRow = new QHBoxLayout;
        auto* title = new QLabel("BODY BATTERY");
        title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b;");
        topRow->addWidget(title);
        topRow->addStretch();

        auto* inputLbl = new QLabel("Vóór training:");
        inputLbl->setStyleSheet("font-size: 11px; color: #64748b;");
        topRow->addWidget(inputLbl);

        spin_ = new QSpinBox(this);
        spin_->setRange(0, 100);
        spin_->setValue(70);
        spin_->setMinimumHeight(30);
        spin_->setMinimumWidth(92);
        topRow->addWidget(spin_);
        layout->addLayout(topRow);

        auto* row = new QHBoxLayout;
        row->setSpacing(18);

        valLbl_ = new QLabel("70");
        valLbl_->setStyleSheet("font-size: 32px; font-weight: 600; color: #0f172a;");
        row->addWidget(valLbl_);

        auto* checkCol = new QVBoxLayout;
        checkCol->setSpacing(0);
        checkLbl_ = new QLabel("Klaar voor training");
        checkLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #16a34a;");
        auto* checkSub = new QLabel("Trainingscheck");
        checkSub->setStyleSheet("font-size: 11px; color: #64748b;");
        checkCol->addWidget(checkLbl_);
        checkCol->addWidget(checkSub);
        row->addLayout(checkCol);

        row->addStretch();
        layout->addLayout(row);

        barTrack_ = new QFrame(this);
        barTrack_->setFixedHeight(12);
        barTrack_->setStyleSheet("background-color: #e2e8f0; border-radius: 6px;");
        auto* barLayout = new QHBoxLayout(barTrack_);
        barLayout->setContentsMargins(0, 0, 0, 0);
        barFill_ = new QFrame(barTrack_);
        barLayout->addWidget(barFill_);
        barLayout->addStretch();
        layout->addStretch();
        layout->addWidget(barTrack_);

        connect(spin_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) {
            refresh(v);
        });
        refresh(70);
    }

    int value() const { return spin_->value(); }

    void setValue(int v) {
        spin_->setValue(qBound(0, v, 100));
        refresh(spin_->value());
    }

    QSpinBox* spinBox() const { return spin_; }

private:
    void refresh(int v) {
        valLbl_->setText(QString::number(v));
        if (v >= 60) {
            checkLbl_->setText("Klaar voor zware training");
            checkLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #16a34a;");
            barFill_->setStyleSheet("background-color: #16a34a; border-radius: 6px;");
        } else if (v >= 35) {
            checkLbl_->setText("Rustige duur / LSD OK");
            checkLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #007cc3;");
            barFill_->setStyleSheet("background-color: #007cc3; border-radius: 6px;");
        } else {
            checkLbl_->setText("Herstel / lichte sessie");
            checkLbl_->setStyleSheet("font-size: 13px; font-weight: 600; color: #dc2626;");
            barFill_->setStyleSheet("background-color: #dc2626; border-radius: 6px;");
        }
        const int fillW = static_cast<int>((v / 100.0) * 240.0);
        barFill_->setFixedWidth(qMax(10, fillW));
    }

    QSpinBox* spin_;
    QLabel* valLbl_;
    QLabel* checkLbl_;
    QFrame* barTrack_;
    QFrame* barFill_;
};

TodayTab::TodayTab(QWidget* parent)
    : QWidget(parent),
    gauge_(new ReadinessGauge),
    gaugeSummary_(new QLabel),
    trendChart_(nullptr),
    slaapCard_(new SlaapscoreCard(this)),
    bodyBatteryCard_(new BodyBatteryCard(this)),
    lockedSleepScore_(70),
    soreness_(makeSlider(1, 5, 1)),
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

    // 1. Bovenaan: Training Readiness & Herstel
    gaugeSummary_->setAlignment(Qt::AlignCenter);
    gaugeSummary_->setWordWrap(true);
    gaugeSummary_->setProperty("class", "muted");

    auto* gaugeCol = new QVBoxLayout;
    gaugeCol->addWidget(gauge_, 0, Qt::AlignCenter);
    gaugeCol->addWidget(gaugeSummary_);

    auto* cardsRow = new QHBoxLayout;
    cardsRow->setSpacing(14);
    cardsRow->addWidget(slaapCard_, 1);
    cardsRow->addWidget(bodyBatteryCard_, 1);

    auto* sorenessRow = new QHBoxLayout;
    sorenessRow->setSpacing(12);
    auto* sorenessNameLbl = new QLabel("Muscle soreness");
    sorenessNameLbl->setMinimumWidth(115);
    sorenessValue_->setMinimumWidth(78);
    sorenessValue_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    sorenessRow->addWidget(sorenessNameLbl, 0);
    sorenessRow->addWidget(soreness_, 1);
    sorenessRow->addWidget(sorenessValue_, 0);

    auto* recCol = new QVBoxLayout;
    recCol->setSpacing(12);
    recCol->addLayout(cardsRow);
    recCol->addLayout(sorenessRow);

    auto* readinessTopRow = new QHBoxLayout;
    readinessTopRow->setSpacing(20);
    readinessTopRow->addLayout(gaugeCol, 1);
    readinessTopRow->addLayout(recCol, 2);

    auto* readinessCardLayout = new QVBoxLayout;
    readinessCardLayout->setSpacing(12);
    readinessCardLayout->addLayout(readinessTopRow);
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

    auto syncAll = [this]() {
        updateValueLabels();
        recalculate();
    };

    connect(bodyBatteryCard_->spinBox(), qOverload<int>(&QSpinBox::valueChanged), this, syncAll);
    connect(soreness_, &QSlider::valueChanged, this, syncAll);
    connect(firstType_, qOverload<int>(&QComboBox::currentIndexChanged), this, syncAll);
    connect(secondType_, qOverload<int>(&QComboBox::currentIndexChanged), this, syncAll);
    connect(gapHours_, qOverload<int>(&QSpinBox::valueChanged), this, syncAll);

    slaapCard_->updateData(lockedSleepScore_, "7u 00m", last7DaysSleep());
    syncAll();
}

void TodayTab::checkAndPromptDailySleep() {
    SleepEntry entry;
    if (!hasTodaySleepEntry(entry)) {
        SleepPromptDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            saveTodaySleepEntry(dlg.score(), dlg.duration());
            entry = {QDate::currentDate(), dlg.score(), dlg.duration()};
        } else {
            entry = {QDate::currentDate(), lockedSleepScore_, "7u 00m"};
        }
    }

    lockedSleepScore_ = qBound(0, entry.score, 100);
    slaapCard_->updateData(lockedSleepScore_, entry.duration, last7DaysSleep());
    updateValueLabels();
    recalculate();
}

void TodayTab::setRecoveryValues(int bodyBattery, int sleepScore, int soreness) {
    bodyBatteryCard_->setValue(bodyBattery);
    lockedSleepScore_ = qBound(0, sleepScore, 100);
    slaapCard_->updateData(lockedSleepScore_, "7u 00m", last7DaysSleep());
    soreness_->setValue(qBound(1, soreness, 5));
    updateValueLabels();
    recalculate();
}

void TodayTab::updateValueLabels() {
    const int so = soreness_->value();
    sorenessValue_->setText(QString("%1 / 5").arg(so));
}

void TodayTab::recalculate() {
    auto firstWorkout = std::make_unique<IntervalWorkout>(firstType_->currentText().toStdString());
    firstWorkout->addStep(WorkoutStep(StepType::Warmup, 12.0, 1, 1));
    firstWorkout->addStep(WorkoutStep(StepType::Work, 24.0, 4, 1));
    firstWorkout->addStep(WorkoutStep(StepType::Cooldown, 10.0, 1, 1));

    auto secondWorkout = std::make_unique<LsdWorkout>(secondType_->currentText().toStdString());
    secondWorkout->addStep(WorkoutStep(StepType::Steady, 45.0, 2, 1));

    RecoverySnapshot snap;
    snap.bodyBattery = static_cast<std::uint8_t>(bodyBatteryCard_->value());
    snap.sleepScore = static_cast<std::uint8_t>(lockedSleepScore_);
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