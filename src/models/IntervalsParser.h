#ifndef ENDURANCEHUB_INTERVALSPARSER_H
#define ENDURANCEHUB_INTERVALSPARSER_H

#include <QByteArray>
#include <QString>
#include <vector>

#include "models/hardwaresyncmodels.h"

namespace endurancehub {

// Zet de JSON-antwoorden van de Intervals.icu REST-API om naar de eigen types (SyncedActivity, SyncedRoute,
// SyncedWellness). De klasse doet geen netwerkverkeer en kent geen UI, zodat de verwerking zonder API-sleutel en
// zonder venster getest kan worden met een vast voorbeeldantwoord.
class IntervalsParser {
public:
    // Verwerkt het antwoord van /activities (een JSON-lijst). Elke activiteit wordt een SyncedActivity; met
    // withRoutes wordt van elke activiteit van minstens 0,5 km ook een route afgeleid. Geeft false terug (en laat de
    // lijsten leeg) als het antwoord geen geldige JSON-lijst is, bv. een foutmelding ("ERROR:...") of een object.
    static bool parseActivities(const QByteArray& json, bool withRoutes,
                                std::vector<SyncedActivity>& activities, std::vector<SyncedRoute>& routes);

    // Verwerkt het antwoord van /wellness (een JSON-lijst met één object per dag). Dagen zonder enige waarde
    // (geen slaap, rusthartslag, HRV of Body Battery) worden overgeslagen. Een ongeldig antwoord geeft een lege lijst.
    static std::vector<SyncedWellness> parseWellness(const QByteArray& json);

    // Het routetype bij een sporttype van Intervals.icu: "Trail", "Fiets", "Wandeling" of anders "Weg / Duur".
    static QString mapRouteType(const QString& sportType);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_INTERVALSPARSER_H
