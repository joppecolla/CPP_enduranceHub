#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

class QSerialPort;

namespace endurancehub {

// Vereiste 51: useful Qt class (self made)
// Tweede zelfgemaakte Qt-klasse (naast ReadinessGauge): een QObject met Q_OBJECT, signals en slots.
// PsocLink verbindt de app via een seriële poort (UART over USB) met het PSoC 6-bord. Ze is een QObject,
// zodat ze signals kan uitzenden: de app blokkeert nooit op het bord, Qt roept handleIncoming() aan zodra er
// bytes binnenkomen en PsocLink zendt dan acknowledged(), buttonPressed() of logReceived() uit.
// Wat er over de lijn gaat (de regels READY/WORKOUT/RECOVERY en ACK/BTN/LOG) staat in PsocProtocol.
//
// De module Qt Serial Port is optioneel: is ze niet geïnstalleerd, dan bouwt de app toch (isSupported() is
// dan false en open() meldt een fout), zodat het project op een pc zonder die module nog steeds bouwt.
class PsocLink : public QObject {
    Q_OBJECT

public:
    explicit PsocLink(QObject* parent = nullptr);
    ~PsocLink() override;

    static bool isSupported();             // true als de app met Qt Serial Port gebouwd is
    static QStringList availablePorts();   // bv. "COM5"; leeg zonder Qt Serial Port

    bool open(const QString& portName);
    void close();
    bool isOpen() const;
    QString portName() const { return portName_; }
    QString lastError() const { return lastError_; }

    // Verwerkt binnengekomen bytes: verzamelt ze tot een volledige regel en zendt het bijbehorende signal uit.
    // Publiek zodat ze zonder bord getest kan worden (tests/test_psoclink.cpp).
    void handleIncoming(const QByteArray& bytes);

public slots:
    void sendReadiness(int score);   // onthoudt de score en stuurt ze opnieuw na (her)verbinden
    void sendWorkout(const QString& name, double minutes, bool ok);
    void sendRecovery(double sleepHours, int hrvMs, int bodyBattery);

signals:
    void connectionChanged(bool open);
    void acknowledged(int score);
    void buttonPressed();
    void logReceived(const QString& text);
    void errorOccurred(const QString& message);

private:
    void write(const QByteArray& line);

    QSerialPort* port_ = nullptr;   // blijft nullptr zonder Qt Serial Port
    QByteArray buffer_;
    QString portName_;
    QString lastError_;
    int lastScore_ = -1;            // -1: nog geen score bekend
};

} // namespace endurancehub
