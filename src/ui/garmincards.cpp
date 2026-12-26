#include "ui/garmincards.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include "ui/garminUiHelper.h"

namespace endurancehub {

// ---------- WeeklySleepChart ----------

WeeklySleepChart::WeeklySleepChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(95);
}

void WeeklySleepChart::setEntries(const QList<SleepEntry>& entries) {
    m_entries = entries;
    update();
}

void WeeklySleepChart::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    if (m_entries.isEmpty()) return;

    int count = m_entries.size();
    int bottomLabelH = 18;
    int topPad = 14;
    int chartH = height() - bottomLabelH - topPad;
    double colW = static_cast<double>(width()) / count;
    int barW = qMin(22, static_cast<int>(colW * 0.48));

    // Subtiele basislijn
    p.setPen(QColor("#e5e7eb"));
    p.drawLine(0, topPad + chartH, width(), topPad + chartH);

    QStringList dayLetters = {"", "M", "D", "W", "D", "V", "Z", "Z"};

    for (int i = 0; i < count; ++i) {
        const auto& e = m_entries[i];
        int centerX = static_cast<int>((i + 0.5) * colW);

        // Staaf tekenen als er een score is
        if (e.score > 0) {
            int barH = static_cast<int>((e.score / 100.0) * chartH);
            int x = centerX - barW / 2;
            int y = topPad + chartH - barH;

            // Garmin-blauw (#1a73e8), paars/roze bij hoge score optioneel
            QColor barColor = (i == count - 1) ? QColor("#0b6efd") : QColor("#5b9bf8");
            p.setBrush(barColor);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(x, y, barW, barH, 4, 4);

            // Score klein boven het staafje
            p.setPen(QColor("#57606a"));
            p.setFont(QFont("Segoe UI", 8));
            p.drawText(QRect(centerX - 15, y - 14, 30, 14), Qt::AlignCenter, QString::number(e.score));
        }

        // Dagletter onderaan (zoals D W V Z Z M in Garmin)
        p.setPen(i == count - 1 ? QColor("#1f2328") : QColor("#656d76"));
        QFont f("Segoe UI", 8);
        f.setBold(i == count - 1);
        p.setFont(f);
        QString letter = dayLetters[e.date.dayOfWeek()];
        p.drawText(QRect(centerX - 12, topPad + chartH + 2, 24, bottomLabelH), Qt::AlignCenter, letter);
    }
}

// ---------- SlaapscoreCard ----------

SlaapscoreCard::SlaapscoreCard(QWidget* parent) : QFrame(parent) {
    setProperty("metricCard", true);

    auto* main = new QVBoxLayout(this);
    main->setContentsMargins(18, 16, 18, 14);
    main->setSpacing(10);

    // Header
    auto* header = new QLabel("💤  Slaapscore  🔒");
    header->setProperty("cardHeader", true);
    main->addWidget(header);

    // Metrics rij (Groot getal + Kwaliteit + Tijdsduur)
    auto* metrics = new QHBoxLayout();
    metrics->setSpacing(22);

    scoreLbl = new QLabel("--");
    scoreLbl->setProperty("cardBigValue", true);
    metrics->addWidget(scoreLbl);

    auto* qualBox = new QVBoxLayout();
    qualBox->setSpacing(1);
    qualValLbl = new QLabel("-");
    qualValLbl->setProperty("cardValue", true);
    auto* qualSub = new QLabel("Kwaliteit");
    qualSub->setProperty("cardCaption", true);
    qualBox->addWidget(qualValLbl);
    qualBox->addWidget(qualSub);
    metrics->addLayout(qualBox);

    auto* durBox = new QVBoxLayout();
    durBox->setSpacing(1);
    durValLbl = new QLabel("-");
    durValLbl->setProperty("cardValue", true);
    auto* durSub = new QLabel("Tijdsduur");
    durSub->setProperty("cardCaption", true);
    durBox->addWidget(durValLbl);
    durBox->addWidget(durSub);
    metrics->addLayout(durBox);

    metrics->addStretch();
    main->addLayout(metrics);

    // Weekgrafiek onderaan de kaart
    chart = new WeeklySleepChart();
    main->addWidget(chart);
}

void SlaapscoreCard::updateData(int score, const QString& duration, const QList<SleepEntry>& history) {
    scoreLbl->setText(QString::number(score));
    qualValLbl->setText(SleepStorage::qualityLabel(score));
    durValLbl->setText(duration);
    chart->setEntries(history);
}

// ---------- BodyBatteryCard ----------

BodyBatteryCard::BodyBatteryCard(QWidget* parent) : QFrame(parent) {
    setProperty("metricCard", true);

    auto* main = new QVBoxLayout(this);
    main->setContentsMargins(18, 16, 18, 14);
    main->setSpacing(10);

    // Header + compacte invoer rechtsboven
    auto* headerRow = new QHBoxLayout();
    auto* header = new QLabel("⚡  Body Battery");
    header->setProperty("cardHeader", true);
    headerRow->addWidget(header);
    headerRow->addStretch();

    auto* inputLbl = new QLabel("Vóór training:");
    inputLbl->setProperty("cardCaption", true);
    headerRow->addWidget(inputLbl);

    bbSpin = new QSpinBox();
    bbSpin->setRange(5, 100);
    bbSpin->setValue(55);
    headerRow->addWidget(bbSpin);
    main->addLayout(headerRow);

    // Metrics rij (Groot getal + Status + Trainingsadvies)
    auto* metrics = new QHBoxLayout();
    metrics->setSpacing(22);

    bigValLbl = new QLabel("55");
    bigValLbl->setProperty("cardBigValue", true);
    metrics->addWidget(bigValLbl);

    auto* statusBox = new QVBoxLayout();
    statusBox->setSpacing(1);
    statusValLbl = new QLabel("Voldoende");
    statusValLbl->setProperty("cardValue", true);
    auto* statusSub = new QLabel("Energieniveau");
    statusSub->setProperty("cardCaption", true);
    statusBox->addWidget(statusValLbl);
    statusBox->addWidget(statusSub);
    metrics->addLayout(statusBox);

    auto* adviceBox = new QVBoxLayout();
    adviceBox->setSpacing(1);
    adviceValLbl = new QLabel("Groen licht");
    adviceValLbl->setProperty("cardValue", true);
    auto* adviceSub = new QLabel("Trainingscheck");
    adviceSub->setProperty("cardCaption", true);
    adviceBox->addWidget(adviceValLbl);
    adviceBox->addWidget(adviceSub);
    metrics->addLayout(adviceBox);

    metrics->addStretch();
    main->addLayout(metrics);

    // Visuele energiebalk onderaan ter vervanging van de Garmin-lijn
    barBg = new QFrame();
    barBg->setFixedHeight(14);
    barBg->setProperty("energyBar", "track");
    auto* barLayout = new QHBoxLayout(barBg);
    barLayout->setContentsMargins(0, 0, 0, 0);
    barFill = new QFrame();
    barFill->setProperty("energyBar", "fill");
    barFill->setMinimumWidth(12);   // ook bij een lage waarde blijft er iets zichtbaar
    barLayout->addWidget(barFill);
    barLayout->addStretch();
    main->addStretch();
    main->addWidget(barBg);

    connect(bbSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
        updateVisuals(val);
        emit bodyBatteryChanged(val);
    });
    updateVisuals(55);
}

int BodyBatteryCard::value() const { return bbSpin->value(); }

void BodyBatteryCard::updateVisuals(int val) {
    bigValLbl->setText(QString::number(val));
    if (val >= 60) {
        statusValLbl->setText("Hoog");
        GarminUiHelper::setTone(statusValLbl, "good");
        adviceValLbl->setText("Interval / zwaar OK");
        GarminUiHelper::setTone(adviceValLbl, "");
        GarminUiHelper::setTone(barFill, "good");
    } else if (val >= 35) {
        statusValLbl->setText("Gemiddeld");
        GarminUiHelper::setTone(statusValLbl, "info");
        adviceValLbl->setText("Rustige duur / LSD");
        GarminUiHelper::setTone(adviceValLbl, "");
        GarminUiHelper::setTone(barFill, "info");
    } else {
        statusValLbl->setText("Laag");
        GarminUiHelper::setTone(statusValLbl, "bad");
        GarminUiHelper::setTone(adviceValLbl, "bad");
        adviceValLbl->setText("Herstel / overslaan");
        GarminUiHelper::setTone(barFill, "bad");
    }
    // De vulling is een deel van de balk, geen vaste breedte: de layout verdeelt de ruimte in de
    // verhouding val : (100 - val), dus 100 vult de hele balk en 50 precies de helft, ook als de kaart groeit.
    auto* barLayout = static_cast<QHBoxLayout*>(barBg->layout());
    barLayout->setStretch(0, val);
    barLayout->setStretch(1, 100 - val);
}

} // namespace endurancehub
