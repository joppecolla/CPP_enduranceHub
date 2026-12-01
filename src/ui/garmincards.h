#pragma once
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QPainter>
#include "models/sleepStorage.h"

// Custom widget voor de 7-daagse slaapgrafiek in Garmin-stijl
class WeeklySleepChart : public QWidget {
    Q_OBJECT
public:
    explicit WeeklySleepChart(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(95);
    }

    void setEntries(const QList<SleepEntry> &entries) {
        m_entries = entries;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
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
            const auto &e = m_entries[i];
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

private:
    QList<SleepEntry> m_entries;
};

// Kaart 1: Slaapscore (1-op-1 Garmin layout, read-only)
class SlaapscoreCard : public QFrame {
    Q_OBJECT
public:
    explicit SlaapscoreCard(QWidget *parent = nullptr) : QFrame(parent) {
        setStyleSheet(R"(
            SlaapscoreCard {
                background-color: #ffffff;
                border: 1px solid #e1e4e8;
                border-radius: 12px;
            }
            QLabel { font-family: 'Segoe UI'; }
        )");

        auto *main = new QVBoxLayout(this);
        main->setContentsMargins(18, 16, 18, 14);
        main->setSpacing(10);

        // Header
        auto *header = new QLabel("💤  Slaapscore  🔒");
        header->setStyleSheet("font-size: 14px; font-weight: 600; color: #1f2328;");
        main->addWidget(header);

        // Metrics rij (Groot getal + Kwaliteit + Tijdsduur)
        auto *metrics = new QHBoxLayout();
        metrics->setSpacing(22);

        scoreLbl = new QLabel("--");
        scoreLbl->setStyleSheet("font-size: 36px; font-weight: 400; color: #1f2328;");
        metrics->addWidget(scoreLbl);

        auto *qualBox = new QVBoxLayout();
        qualBox->setSpacing(1);
        qualValLbl = new QLabel("-");
        qualValLbl->setStyleSheet("font-size: 14px; font-weight: 500; color: #1f2328;");
        auto *qualSub = new QLabel("Kwaliteit");
        qualSub->setStyleSheet("font-size: 11px; color: #656d76;");
        qualBox->addWidget(qualValLbl);
        qualBox->addWidget(qualSub);
        metrics->addLayout(qualBox);

        auto *durBox = new QVBoxLayout();
        durBox->setSpacing(1);
        durValLbl = new QLabel("-");
        durValLbl->setStyleSheet("font-size: 14px; font-weight: 500; color: #1f2328;");
        auto *durSub = new QLabel("Tijdsduur");
        durSub->setStyleSheet("font-size: 11px; color: #656d76;");
        durBox->addWidget(durValLbl);
        durBox->addWidget(durSub);
        metrics->addLayout(durBox);

        metrics->addStretch();
        main->addLayout(metrics);

        // Weekgrafiek onderaan de kaart
        chart = new WeeklySleepChart();
        main->addWidget(chart);
    }

    void updateData(int score, const QString &duration, const QList<SleepEntry> &history) {
        scoreLbl->setText(QString::number(score));
        qualValLbl->setText(SleepStorage::qualityLabel(score));
        durValLbl->setText(duration);
        chart->setEntries(history);
    }

private:
    QLabel *scoreLbl;
    QLabel *qualValLbl;
    QLabel *durValLbl;
    WeeklySleepChart *chart;
};

// Kaart 2: Body Battery (Garmin layout + directe invoer voor training)
class BodyBatteryCard : public QFrame {
    Q_OBJECT
public:
    explicit BodyBatteryCard(QWidget *parent = nullptr) : QFrame(parent) {
        setStyleSheet(R"(
            BodyBatteryCard {
                background-color: #ffffff;
                border: 1px solid #e1e4e8;
                border-radius: 12px;
            }
            QLabel { font-family: 'Segoe UI'; }
            QSpinBox {
                border: 1px solid #d0d7de; border-radius: 6px;
                padding: 4px 8px; font-size: 14px; font-weight: 600;
                background: #f6f8fa; color: #1f2328;
            }
        )");

        auto *main = new QVBoxLayout(this);
        main->setContentsMargins(18, 16, 18, 14);
        main->setSpacing(10);

        // Header + compacte invoer rechtsboven
        auto *headerRow = new QHBoxLayout();
        auto *header = new QLabel("⚡  Body Battery");
        header->setStyleSheet("font-size: 14px; font-weight: 600; color: #1f2328;");
        headerRow->addWidget(header);
        headerRow->addStretch();

        auto *inputLbl = new QLabel("Vóór training:");
        inputLbl->setStyleSheet("font-size: 11px; color: #656d76;");
        headerRow->addWidget(inputLbl);

        bbSpin = new QSpinBox();
        bbSpin->setRange(5, 100);
        bbSpin->setValue(55);
        headerRow->addWidget(bbSpin);
        main->addLayout(headerRow);

        // Metrics rij (Groot getal + Status + Trainingsadvies)
        auto *metrics = new QHBoxLayout();
        metrics->setSpacing(22);

        bigValLbl = new QLabel("55");
        bigValLbl->setStyleSheet("font-size: 36px; font-weight: 400; color: #1f2328;");
        metrics->addWidget(bigValLbl);

        auto *statusBox = new QVBoxLayout();
        statusBox->setSpacing(1);
        statusValLbl = new QLabel("Voldoende");
        statusValLbl->setStyleSheet("font-size: 14px; font-weight: 500; color: #1a7f37;");
        auto *statusSub = new QLabel("Energieniveau");
        statusSub->setStyleSheet("font-size: 11px; color: #656d76;");
        statusBox->addWidget(statusValLbl);
        statusBox->addWidget(statusSub);
        metrics->addLayout(statusBox);

        auto *adviceBox = new QVBoxLayout();
        adviceBox->setSpacing(1);
        adviceValLbl = new QLabel("Groen licht");
        adviceValLbl->setStyleSheet("font-size: 14px; font-weight: 500; color: #1f2328;");
        auto *adviceSub = new QLabel("Trainingscheck");
        adviceSub->setStyleSheet("font-size: 11px; color: #656d76;");
        adviceBox->addWidget(adviceValLbl);
        adviceBox->addWidget(adviceSub);
        metrics->addLayout(adviceBox);

        metrics->addStretch();
        main->addLayout(metrics);

        // Visuele energiebalk onderaan ter vervanging van de Garmin-lijn
        barBg = new QFrame();
        barBg->setFixedHeight(14);
        barBg->setStyleSheet("background-color: #eef2f6; border-radius: 7px;");
        auto *barLayout = new QHBoxLayout(barBg);
        barLayout->setContentsMargins(0, 0, 0, 0);
        barFill = new QFrame();
        barFill->setStyleSheet("background-color: #0b6efd; border-radius: 7px;");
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

    int value() const { return bbSpin->value(); }

signals:
    void bodyBatteryChanged(int newValue);

private:
    void updateVisuals(int val) {
        bigValLbl->setText(QString::number(val));
        if (val >= 60) {
            statusValLbl->setText("Hoog");
            statusValLbl->setStyleSheet("font-size: 14px; font-weight: 600; color: #1a7f37;");
            adviceValLbl->setText("Interval / zwaar OK");
            barFill->setStyleSheet("background-color: #1a7f37; border-radius: 7px;");
        } else if (val >= 35) {
            statusValLbl->setText("Gemiddeld");
            statusValLbl->setStyleSheet("font-size: 14px; font-weight: 600; color: #0b6efd;");
            adviceValLbl->setText("Rustige duur / LSD");
            barFill->setStyleSheet("background-color: #0b6efd; border-radius: 7px;");
        } else {
            statusValLbl->setText("Laag");
            statusValLbl->setStyleSheet("font-size: 14px; font-weight: 600; color: #cf222e;");
            adviceValLbl->setStyleSheet("font-size: 14px; font-weight: 600; color: #cf222e;");
            adviceValLbl->setText("Herstel / overslaan");
            barFill->setStyleSheet("background-color: #cf222e; border-radius: 7px;");
        }
        int fillW = static_cast<int>((val / 100.0) * 260);
        barFill->setFixedWidth(qMax(12, fillW));
    }

    QSpinBox *bbSpin;
    QLabel *bigValLbl;
    QLabel *statusValLbl;
    QLabel *adviceValLbl;
    QFrame *barBg;
    QFrame *barFill;
};