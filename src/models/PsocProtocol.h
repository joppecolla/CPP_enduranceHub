#pragma once

#include <QByteArray>
#include <QString>

namespace endurancehub {

// Het tekstprotocol tussen de app en het PSoC 6-bord (UART via USB). Elke boodschap is één regel,
// afgesloten met '\n' (het bord stuurt "\r\n"; de '\r' wordt bij het lezen weggehaald). Deze klasse kent geen seriële poort: ze maakt en leest enkel de regels,
// zodat ze zonder bord getest kan worden.
//
//   app -> bord:  READY:<score>\n
//                 WORKOUT:<naam>|<minuten>|<ok>\n        (ok: 1 = geen probleem, 0 = back-to-back-waarschuwing)
//                 RECOVERY:<slaapuren>|<hrv>|<bodybattery>\n
//   bord -> app:  ACK:<score>\n   (het bord heeft de score ontvangen)
//                 BTN\n           (de knop op het bord is ingedrukt)
//                 LOG:<tekst>\n   (debugtekst van de firmware, wordt genegeerd)
class PsocProtocol {
public:
    struct Message {
        enum class Type { Invalid, Ack, Button, Log };
        Type type = Type::Invalid;
        int value = 0;     // bij Ack: de score
        QString text;      // bij Log: de tekst
    };

    static constexpr int kMaxNameLength = 20;   // zo breed is de regel op het scherm van het bord

    static QByteArray formatReady(int score);
    static QByteArray formatWorkout(const QString& name, double minutes, bool ok);
    static QByteArray formatRecovery(double sleepHours, int hrvMs, int bodyBattery);

    static Message parseLine(const QByteArray& line);
};

} // namespace endurancehub
