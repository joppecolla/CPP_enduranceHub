#include "models/IntervalsParser.h"

namespace endurancehub {

// Nog niet geïmplementeerd: de tests in tests/test_intervalsparser.cpp falen bewust (TDD, stap rood).
bool IntervalsParser::parseActivities(const QByteArray&, bool, std::vector<SyncedActivity>&, std::vector<SyncedRoute>&) {
    return false;
}
std::vector<SyncedWellness> IntervalsParser::parseWellness(const QByteArray&) { return {}; }
QString IntervalsParser::mapRouteType(const QString&) { return {}; }

} // namespace endurancehub
