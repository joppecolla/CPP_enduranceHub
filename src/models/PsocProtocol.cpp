#include "models/PsocProtocol.h"

#include <algorithm>
#include <cmath>

namespace endurancehub {

namespace {
// Een waarde voor het bord: een getal, of "-" als de waarde onbekend is (negatief).
QString numberOrDash(double value, int decimals) {
    return value < 0.0 ? QString("-") : QString::number(value, 'f', decimals);
}

// De velden in WORKOUT zijn gescheiden door '|' en een boodschap eindigt op '\n': die tekens mogen
// dus niet in de naam zitten, anders leest het bord een verkeerd veld of een halve regel.
QString cleanName(QString name) {
    name.replace('|', ' ');
    name.replace('\r', ' ');
    name.replace('\n', ' ');
    return name.left(PsocProtocol::kMaxNameLength);
}
} // namespace

QByteArray PsocProtocol::formatReady(int score) {
    return QString("READY:%1\n").arg(std::clamp(score, 0, 100)).toUtf8();
}

QByteArray PsocProtocol::formatWorkout(const QString& name, double minutes, bool ok) {
    return QString("WORKOUT:%1|%2|%3\n")
        .arg(cleanName(name))
        .arg(static_cast<int>(std::lround(std::max(0.0, minutes))))
        .arg(ok ? 1 : 0)
        .toUtf8();
}

QByteArray PsocProtocol::formatRecovery(double sleepHours, int hrvMs, int bodyBattery) {
    return QString("RECOVERY:%1|%2|%3\n")
        .arg(numberOrDash(sleepHours, 1))
        .arg(numberOrDash(hrvMs, 0))
        .arg(numberOrDash(bodyBattery, 0))
        .toUtf8();
}

PsocProtocol::Message PsocProtocol::parseLine(const QByteArray& rawLine) {
    const QByteArray line = rawLine.trimmed();   // haalt '\n' en '\r' weg
    Message message;

    if (line == "BTN") {
        message.type = Message::Type::Button;
    } else if (line.startsWith("ACK:")) {
        bool ok = false;
        const int score = line.mid(4).toInt(&ok);
        if (ok) {
            message.type = Message::Type::Ack;
            message.value = score;
        }
    } else if (line.startsWith("LOG:")) {
        message.type = Message::Type::Log;
        message.text = QString::fromUtf8(line.mid(4));
    }
    return message;   // alles anders blijft Invalid
}

} // namespace endurancehub
