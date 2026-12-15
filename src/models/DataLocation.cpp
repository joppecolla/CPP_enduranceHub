#include "models/DataLocation.h"

namespace endurancehub {

// Nog niet geïmplementeerd: de tests in tests/test_datalocation.cpp falen bewust (TDD, stap rood).
DataLocationInfo DataLocation::resolve(const QDir&, const QString&, bool) { return {}; }
DataLocationInfo DataLocation::current() { return {}; }
QDir DataLocation::projectRoot() { return QDir::current(); }

} // namespace endurancehub
