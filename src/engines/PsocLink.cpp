#include "engines/PsocLink.h"

#include "models/PsocProtocol.h"

#ifdef ENDURANCEHUB_HAS_SERIALPORT
#include <QSerialPort>
#include <QSerialPortInfo>
#endif

namespace endurancehub {

namespace {
// Een regel van het protocol is kort; blijft er zonder regeleinde meer dan dit binnenkomen, dan is het rommel.
constexpr int kMaxBufferedBytes = 1024;
constexpr int kBaudRate = 115200;
}

PsocLink::PsocLink(QObject* parent) : QObject(parent) {
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    port_ = new QSerialPort(this);
    connect(port_, &QSerialPort::readyRead, this, [this]() { handleIncoming(port_->readAll()); });
    connect(port_, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
        // ResourceError: de USB-kabel is uitgetrokken terwijl de poort open stond.
        if (error == QSerialPort::ResourceError) {
            lastError_ = port_->errorString();
            close();
            emit errorOccurred(lastError_);
        }
    });
#endif
}

PsocLink::~PsocLink() { close(); }

bool PsocLink::isSupported() {
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    return true;
#else
    return false;
#endif
}

QStringList PsocLink::availablePorts() {
    QStringList names;
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    const QList<QSerialPortInfo> infos = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo& info : infos) names << info.portName();
#endif
    return names;
}

bool PsocLink::open(const QString& portName) {
    if (!port_) {
        lastError_ = "Qt Serial Port is niet geinstalleerd: de app is zonder bordkoppeling gebouwd.";
        emit errorOccurred(lastError_);
        return false;
    }
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    close();
    port_->setPortName(portName);
    port_->setBaudRate(kBaudRate);
    port_->setDataBits(QSerialPort::Data8);
    port_->setParity(QSerialPort::NoParity);
    port_->setStopBits(QSerialPort::OneStop);
    port_->setFlowControl(QSerialPort::NoFlowControl);

    if (!port_->open(QIODevice::ReadWrite)) {
        lastError_ = port_->errorString();
        emit errorOccurred(lastError_);
        return false;
    }
    portName_ = portName;
    lastError_.clear();
    buffer_.clear();
    emit connectionChanged(true);
    if (lastScore_ >= 0) sendReadiness(lastScore_);   // het bord meteen de huidige score geven
    return true;
#else
    Q_UNUSED(portName);
    return false;
#endif
}

void PsocLink::close() {
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    if (port_ && port_->isOpen()) {
        port_->close();
        portName_.clear();
        emit connectionChanged(false);
    }
#endif
}

bool PsocLink::isOpen() const {
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    return port_ && port_->isOpen();
#else
    return false;
#endif
}

void PsocLink::write(const QByteArray& line) {
#ifdef ENDURANCEHUB_HAS_SERIALPORT
    if (isOpen()) port_->write(line);
#else
    Q_UNUSED(line);
#endif
}

void PsocLink::sendReadiness(int score) {
    lastScore_ = score;
    write(PsocProtocol::formatReady(score));
}

void PsocLink::sendWorkout(const QString& name, double minutes, bool ok) {
    write(PsocProtocol::formatWorkout(name, minutes, ok));
}

void PsocLink::sendRecovery(double sleepHours, int hrvMs, int bodyBattery) {
    write(PsocProtocol::formatRecovery(sleepHours, hrvMs, bodyBattery));
}

void PsocLink::handleIncoming(const QByteArray& bytes) {
    buffer_.append(bytes);

    int end = buffer_.indexOf('\n');
    while (end >= 0) {
        const QByteArray line = buffer_.left(end);
        buffer_.remove(0, end + 1);

        const PsocProtocol::Message message = PsocProtocol::parseLine(line);
        switch (message.type) {
            case PsocProtocol::Message::Type::Ack: emit acknowledged(message.value); break;
            case PsocProtocol::Message::Type::Button: emit buttonPressed(); break;
            case PsocProtocol::Message::Type::Log: emit logReceived(message.text); break;
            case PsocProtocol::Message::Type::Invalid: break;   // onbekende regels negeren
        }
        end = buffer_.indexOf('\n');
    }

    if (buffer_.size() > kMaxBufferedBytes) buffer_.clear();   // geen regeleinde en te lang: weggooien
}

} // namespace endurancehub
