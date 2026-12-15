#include "models/IntervalsParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <cmath>

namespace endurancehub {

// Vereiste 60: a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
// Verwerking van de Intervals.icu REST-API (de koppeling zelf, met Basic-authenticatie, staat in HardwareSyncTab).
// Deze klasse zet de JSON-antwoorden van /activities en /wellness om naar de eigen types. Ze is apart gezet zodat ze
// zonder API-sleutel getest kan worden: tests/test_intervalsparser.cpp laat vaste, verzonnen antwoorden door de
// parser lopen. Zo kan wie geen sleutel heeft toch nagaan dat de verwerking van echte antwoorden klopt.
bool IntervalsParser::parseActivities(const QByteArray& json, bool withRoutes,
                                      std::vector<SyncedActivity>& activities, std::vector<SyncedRoute>& routes) {
    activities.clear();
    routes.clear();

    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isArray()) {
        return false;   // geen JSON, een object, leeg of een foutmelding ("ERROR:...")
    }

    for (const QJsonValue& value : doc.array()) {
        const QJsonObject obj = value.toObject();

        SyncedActivity act;
        act.id = obj.value("id").toVariant().toString();
        act.title = obj.value("name").toString("Activiteit");
        act.dateStr = obj.value("start_date_local").toString().left(10);
        act.sportType = obj.value("type").toString("Run");
        act.distanceKm = obj.value("distance").toDouble() / 1000.0;
        act.movingTimeSec = obj.value("moving_time").toInt();
        act.elevationGainM = obj.value("total_elevation_gain").toDouble();
        act.avgHrBpm = static_cast<int>(std::lround(obj.value("average_heartrate").toDouble()));
        activities.push_back(act);

        if (withRoutes && act.distanceKm >= 0.5) {
            SyncedRoute route;
            route.name = act.title;
            route.distanceKm = act.distanceKm;
            route.elevationGainM = act.elevationGainM;
            route.routeType = mapRouteType(act.sportType);
            route.source = QStringLiteral("Intervals.icu");
            routes.push_back(route);
        }
    }
    return true;
}

std::vector<SyncedWellness> IntervalsParser::parseWellness(const QByteArray& json) {
    std::vector<SyncedWellness> result;

    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isArray()) {
        return result;
    }

    for (const QJsonValue& value : doc.array()) {
        const QJsonObject obj = value.toObject();

        SyncedWellness w;
        w.dateStr = obj.value("id").toString();
        w.sleepScore = obj.value("sleepScore").toInt();
        w.sleepHours = obj.value("sleepSecs").toDouble() / 3600.0;
        w.restingHrBpm = obj.value("restingHR").toInt();

        // Niet elk horloge levert "hrv"; dan valt het terug op "hrvSDNN". Idem voor de schrijfwijze van Body Battery.
        double hrv = obj.value("hrv").toDouble();
        if (hrv <= 0.0) {
            hrv = obj.value("hrvSDNN").toDouble();
        }
        w.hrvMs = static_cast<int>(std::lround(hrv));

        int bodyBattery = obj.value("bodyBattery").toInt();
        if (bodyBattery <= 0) {
            bodyBattery = obj.value("BodyBattery").toInt();
        }
        w.bodyBattery = bodyBattery;

        // Een dag zonder enige waarde heeft geen nut.
        if (w.sleepScore > 0 || w.sleepHours > 0.05 || w.restingHrBpm > 0 || w.hrvMs > 0 || w.bodyBattery > 0) {
            result.push_back(w);
        }
    }
    return result;
}

QString IntervalsParser::mapRouteType(const QString& sportType) {
    const QString lower = sportType.toLower();
    if (lower.contains("trail")) return QStringLiteral("Trail");
    if (lower.contains("ride") || lower.contains("bike") || lower.contains("cycling")) return QStringLiteral("Fiets");
    if (lower.contains("walk") || lower.contains("hike")) return QStringLiteral("Wandeling");
    return QStringLiteral("Weg / Duur");
}

} // namespace endurancehub
