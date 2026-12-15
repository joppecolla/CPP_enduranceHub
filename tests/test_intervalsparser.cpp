// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor IntervalsParser: de verwerking van de JSON-antwoorden van de Intervals.icu REST-API (de koppeling
// waarvoor de app een eigen API-sleutel nodig heeft). De test gebruikt VASTE, VERZONNEN antwoorden in het formaat
// van Intervals.icu, dus hij draait zonder sleutel en zonder netwerk. Zo is de verwerking te controleren door wie
// de sleutel niet heeft. Deze test is geschreven VOOR de implementatie: eerst een commit waarin hij faalt.
// Wat getest wordt, met het verwachte resultaat:
//  1. activiteiten (3 stuks): velden worden overgenomen (id, naam, datum = eerste 10 tekens van start_date_local,
//     type, afstand m -> km, tijd, hoogtemeters, gemiddelde hartslag afgerond); een numerieke id werkt ook; een
//     ontbrekende naam wordt "Activiteit" en een ontbrekend type "Run"
//  2. routes: met withRoutes een route per activiteit van minstens 0,5 km (hier 2 van de 3), bron "Intervals.icu",
//     routetype "Weg / Duur" voor een loop en "Fiets" voor een rit; zonder withRoutes geen routes
//  3. wellness (4 dagen): slaapduur in uur (27000 s = 7,5 u), HRV valt terug op hrvSDNN en Body Battery op
//     "BodyBattery", HRV wordt afgerond (49,5 -> 50), een dag zonder enige waarde wordt overgeslagen (3 over)
//  4. ongeldige antwoorden (geen JSON, een object in plaats van een lijst, leeg, "ERROR:...") geven false of een
//     lege lijst, zonder fout; een lege lijst "[]" is wel geldig
//  5. mapRouteType: "Trail run" -> Trail, "Ride" -> Fiets, "Hike" -> Wandeling, "Run" -> "Weg / Duur"
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "models/IntervalsParser.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) < (tol))

// Verzonnen antwoord van /activities: een loop met alle velden, een fietsrit met een numerieke id, en een korte
// activiteit zonder naam en type.
static const QByteArray kActivitiesJson = R"([
  {"id": "i1001", "name": "Rustige duurloop", "start_date_local": "2026-01-20T07:30:00", "type": "Run",
   "distance": 10200.0, "moving_time": 3366, "total_elevation_gain": 40.0, "average_heartrate": 138.4},
  {"id": 1002, "name": "Zondagse rit", "start_date_local": "2026-01-18T10:00:00", "type": "Ride",
   "distance": 30000.0, "moving_time": 4500, "total_elevation_gain": 210.5, "average_heartrate": 125.6},
  {"id": "i1003", "start_date_local": "2026-01-17T18:15:00", "distance": 300.0, "moving_time": 120}
])";

// Verzonnen antwoord van /wellness: een volledige dag, een dag met enkel de reserve-velden, een lege dag en een dag
// met een HRV die op een halve waarde eindigt.
static const QByteArray kWellnessJson = R"([
  {"id": "2026-01-20", "sleepScore": 85, "sleepSecs": 27000, "restingHR": 52, "hrv": 49.4, "bodyBattery": 80},
  {"id": "2026-01-19", "sleepScore": 72, "sleepSecs": 23400, "restingHR": 54, "hrvSDNN": 55.2, "BodyBattery": 70},
  {"id": "2026-01-18"},
  {"id": "2026-01-17", "sleepScore": 66, "sleepSecs": 21600, "restingHR": 56, "hrv": 49.5, "bodyBattery": 60}
])";

int main() {
    // 1 + 2. Activiteiten en routes
    {
        std::vector<SyncedActivity> activities;
        std::vector<SyncedRoute> routes;
        CHECK(IntervalsParser::parseActivities(kActivitiesJson, true, activities, routes));
        CHECK(activities.size() == 3);
        if (activities.size() == 3) {
            const SyncedActivity& run = activities[0];
            CHECK(run.id == "i1001");
            CHECK(run.title == "Rustige duurloop");
            CHECK(run.dateStr == "2026-01-20");
            CHECK(run.sportType == "Run");
            CHECK_NEAR(run.distanceKm, 10.2, 1e-9);
            CHECK(run.movingTimeSec == 3366);
            CHECK_NEAR(run.elevationGainM, 40.0, 1e-9);
            CHECK(run.avgHrBpm == 138);

            CHECK(activities[1].id == "1002");
            CHECK(activities[1].avgHrBpm == 126);   // 125,6 wordt afgerond

            CHECK(activities[2].title == "Activiteit");
            CHECK(activities[2].sportType == "Run");
        }

        CHECK(routes.size() == 2);   // de activiteit van 300 m is te kort voor een route
        if (routes.size() == 2) {
            CHECK(routes[0].name == "Rustige duurloop");
            CHECK(routes[0].routeType == "Weg / Duur");
            CHECK(routes[0].source == "Intervals.icu");
            CHECK_NEAR(routes[0].distanceKm, 10.2, 1e-9);
            CHECK(routes[1].routeType == "Fiets");
        }

        std::vector<SyncedActivity> noRouteActivities;
        std::vector<SyncedRoute> noRoutes;
        CHECK(IntervalsParser::parseActivities(kActivitiesJson, false, noRouteActivities, noRoutes));
        CHECK(noRouteActivities.size() == 3);
        CHECK(noRoutes.empty());
    }

    // 3. Wellness
    {
        const std::vector<SyncedWellness> wellness = IntervalsParser::parseWellness(kWellnessJson);
        CHECK(wellness.size() == 3);
        if (wellness.size() == 3) {
            CHECK(wellness[0].dateStr == "2026-01-20");
            CHECK(wellness[0].sleepScore == 85);
            CHECK_NEAR(wellness[0].sleepHours, 7.5, 1e-9);
            CHECK(wellness[0].restingHrBpm == 52);
            CHECK(wellness[0].hrvMs == 49);
            CHECK(wellness[0].bodyBattery == 80);

            CHECK(wellness[1].dateStr == "2026-01-19");
            CHECK(wellness[1].hrvMs == 55);          // via hrvSDNN
            CHECK(wellness[1].bodyBattery == 70);    // via "BodyBattery"

            CHECK(wellness[2].dateStr == "2026-01-17");
            CHECK(wellness[2].hrvMs == 50);          // 49,5 wordt afgerond naar 50
        }
    }

    // 4. Ongeldige antwoorden
    {
        std::vector<SyncedActivity> activities;
        std::vector<SyncedRoute> routes;
        CHECK(!IntervalsParser::parseActivities("dit is geen json", true, activities, routes));
        CHECK(!IntervalsParser::parseActivities("{\"id\": 1}", true, activities, routes));
        CHECK(!IntervalsParser::parseActivities("", true, activities, routes));
        CHECK(!IntervalsParser::parseActivities("ERROR:Host not found", true, activities, routes));
        CHECK(activities.empty() && routes.empty());

        CHECK(IntervalsParser::parseActivities("[]", true, activities, routes));
        CHECK(activities.empty());

        CHECK(IntervalsParser::parseWellness("dit is geen json").empty());
        CHECK(IntervalsParser::parseWellness("{\"id\": 1}").empty());
        CHECK(IntervalsParser::parseWellness("").empty());
        CHECK(IntervalsParser::parseWellness("ERROR:Host not found").empty());
    }

    // 5. Routetype
    CHECK(IntervalsParser::mapRouteType("Trail run") == "Trail");
    CHECK(IntervalsParser::mapRouteType("Ride") == "Fiets");
    CHECK(IntervalsParser::mapRouteType("Hike") == "Wandeling");
    CHECK(IntervalsParser::mapRouteType("Run") == "Weg / Duur");

    if (failures == 0) std::cout << "All Intervals parser tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
