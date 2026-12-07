#pragma once

#include <QFrame>
#include <QList>
#include <QString>
#include <QWidget>

#include "models/sleepStorage.h"

class QLabel;
class QPaintEvent;
class QSpinBox;

namespace endurancehub {

// Custom widget voor de 7-daagse slaapgrafiek in Garmin-stijl
class WeeklySleepChart : public QWidget {
    Q_OBJECT
public:
    explicit WeeklySleepChart(QWidget* parent = nullptr);

    void setEntries(const QList<SleepEntry>& entries);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QList<SleepEntry> m_entries;
};

// Kaart 1: Slaapscore (1-op-1 Garmin layout, read-only)
class SlaapscoreCard : public QFrame {
    Q_OBJECT
public:
    explicit SlaapscoreCard(QWidget* parent = nullptr);

    void updateData(int score, const QString& duration, const QList<SleepEntry>& history);

private:
    QLabel* scoreLbl;
    QLabel* qualValLbl;
    QLabel* durValLbl;
    WeeklySleepChart* chart;
};

// Kaart 2: Body Battery (Garmin layout + directe invoer voor training)
class BodyBatteryCard : public QFrame {
    Q_OBJECT
public:
    explicit BodyBatteryCard(QWidget* parent = nullptr);

    int value() const;

signals:
    void bodyBatteryChanged(int newValue);

private:
    void updateVisuals(int val);

    QSpinBox* bbSpin;
    QLabel* bigValLbl;
    QLabel* statusValLbl;
    QLabel* adviceValLbl;
    QFrame* barBg;
    QFrame* barFill;
};

} // namespace endurancehub
