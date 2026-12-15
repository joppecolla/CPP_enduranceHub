#ifndef ENDURANCEHUB_DEMODATAGENERATOR_H
#define ENDURANCEHUB_DEMODATAGENERATOR_H

#include <QDate>
#include <QString>
#include <vector>

#include "models/gearprmodels.h"
#include "models/hardwaresyncmodels.h"

namespace endurancehub {

// Verzonnen maar realistische gegevens voor de demo-modus, zodat de app zonder Garmin of API-sleutel te gebruiken is.
struct DemoData {
    std::vector<SyncedWellness> wellness;       // 14 opeenvolgende dagen, de laatste is "vandaag"
    std::vector<SyncedActivity> activities;     // hardloopsessies in diezelfde 14 dagen
    std::vector<SyncedRoute> routes;
    std::vector<PersonalRecord> records;        // 5 km, 10 km, halve marathon en marathon
};

// Maakt de demo-data met datums ten opzichte van een opgegeven "vandaag" (zo is de weekgrafiek nooit leeg, ook niet
// als de app maanden later opent). Zelfde dag in, zelfde data uit: er is geen willekeur, dus de klasse is testbaar.
class DemoDataGenerator {
public:
    static constexpr int kDays = 14;

    // Gooit std::invalid_argument als today geen geldige datum is.
    static DemoData generate(const QDate& today);

    // Schrijft de demo-data in de gewone bestandsformaten in de map dir (wordt aangemaakt als ze niet bestaat):
    // synced_activities.txt, synced_routes.txt, synced_wellness.txt, gear_pr_data.txt en sleep_history.csv.
    static void writeFiles(const QString& dir, const DemoData& data);

    // Draait de app in demo-modus (zie DataLocation), dan wordt de demo-map vernieuwd met de data van vandaag, zodat
    // de datums kloppen. Geeft true terug als de demo-map vernieuwd is; draait de app met echte data, dan gebeurt er niets.
    static bool refreshIfDemo(const QDate& today);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_DEMODATAGENERATOR_H
