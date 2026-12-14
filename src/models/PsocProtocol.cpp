#include "models/PsocProtocol.h"

namespace endurancehub {

// Nog niet geïmplementeerd: de tests in tests/test_psocprotocol.cpp falen bewust (TDD, stap rood).
QByteArray PsocProtocol::formatReady(int) { return {}; }
QByteArray PsocProtocol::formatWorkout(const QString&, double, bool) { return {}; }
QByteArray PsocProtocol::formatRecovery(double, int, int) { return {}; }
PsocProtocol::Message PsocProtocol::parseLine(const QByteArray&) { return {}; }

} // namespace endurancehub
