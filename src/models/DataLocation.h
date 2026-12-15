#ifndef ENDURANCEHUB_DATALOCATION_H
#define ENDURANCEHUB_DATALOCATION_H

#include <QDir>
#include <QString>

namespace endurancehub {

// De gekozen datamap en of het om demo-data gaat.
struct DataLocationInfo {
    QString dir;            // absolute map zonder slash op het einde, bv. "C:/project/data" of "C:/project/data/demo"
    bool isDemo = false;
};

// Bepaalt in welke map de app zijn gegevens leest en schrijft: de echte map "data/" of de demo-map "data/demo/".
// De logica zit in resolve() met alles als parameter, zodat ze zonder echte bestanden getest kan worden;
// current() vult die parameters met de echte projectmap en de omgeving van het programma.
class DataLocation {
public:
    // Een van deze bestanden met minstens één gegevensregel (niet leeg, niet enkel "# kolommen") telt als echte data.
    static constexpr const char* kRealDataFiles[] = {"synced_wellness.txt", "synced_activities.txt", "synced_routes.txt"};

    // Volgorde van keuze:
    //  1. forceDemo -> <projectRoot>/data/demo (isDemo = true)
    //  2. overrideDir niet leeg -> die map (isDemo = false; handig voor tests en wie zijn data elders bewaart)
    //  3. <projectRoot>/data bevat echte data -> die map (isDemo = false)
    //  4. anders -> <projectRoot>/data/demo (isDemo = true)
    static DataLocationInfo resolve(const QDir& projectRoot, const QString& overrideDir, bool forceDemo);

    // De map van het draaiende programma: zoekt de projectmap vanaf de programmamap, leest de omgevingsvariabelen
    // ENDURANCEHUB_DATA_DIR (map) en ENDURANCEHUB_DEMO ("1" = demo afdwingen).
    static DataLocationInfo current();

    // De map voor persoonlijke gegevens die nooit in de demo-map horen (bv. de API-sleutel in intervals_config.txt):
    // de overrideDir als die ingesteld is, anders <projectmap>/data.
    static QString realDataDir();

    // De projectmap (de map met CMakeLists.txt en src/), of de huidige werkmap als die niet gevonden wordt.
    static QDir projectRoot();
};

} // namespace endurancehub

#endif // ENDURANCEHUB_DATALOCATION_H
