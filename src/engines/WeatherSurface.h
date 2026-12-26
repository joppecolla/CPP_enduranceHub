#ifndef ENDURANCEHUB_WEATHERSURFACE_H
#define ENDURANCEHUB_WEATHERSURFACE_H

#include <vector>

#include "engines/RaceSimulatorEngine.h"

namespace endurancehub {

// Rekenlogica achter het 3D-weeroppervlak in de wedstrijdsimulator. Geen OpenGL en geen Qt-widgets:
// de klasse berekent enkel getallen (het raster en de hoekpunten), zodat ze zonder venster getest kan worden.
// Het oppervlak toont je verwachte eindtijd (hoogte) voor elke combinatie van temperatuur en tegenwind.

// Raster van verwachte eindtijden: tempSteps punten langs de temperatuur-as, windSteps langs de wind-as.
// De waarde van punt (ti, wi) staat op index wi * tempSteps + ti.
struct WeatherSurfaceGrid {
    int tempSteps = 0;
    int windSteps = 0;
    double tempMinC = 0.0;
    double tempMaxC = 0.0;
    double windMinKmh = 0.0;
    double windMaxKmh = 0.0;
    double minSeconds = 0.0;
    double maxSeconds = 0.0;
    std::vector<double> seconds;

    double at(int ti, int wi) const { return seconds[static_cast<size_t>(wi) * tempSteps + ti]; }
};

// Een punt van het oppervlak, klaar om te tekenen: x = temperatuur en z = wind (beide van -1 tot 1),
// y = tijd (0 = snelste punt van het raster, 1 = traagste), plus een kleur (r, g, b van 0 tot 1).
struct SurfaceVertex {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

class WeatherSurface {
public:
    // Rekent het raster uit met RaceSimulatorEngine::simulate. Het oppervlak gebruikt altijd tegenwind,
    // ook als de simulator op "geen wind" staat, want anders zou de wind-as niets doen. Afstand, tempo en
    // hoogtemeters komen uit `base`. Gooit std::invalid_argument bij minder dan 2 punten per as of een
    // maximum dat kleiner is dan het minimum.
    static WeatherSurfaceGrid compute(const RaceSimulationInput& base,
                                      double tempMinC, double tempMaxC,
                                      double windMinKmh, double windMaxKmh,
                                      int tempSteps, int windSteps);

    // Eén hoekpunt per rasterpunt, in dezelfde volgorde als grid.seconds.
    static std::vector<SurfaceVertex> buildVertices(const WeatherSurfaceGrid& grid);

    // Twee driehoeken per rasterhokje. Voor hokje (ti, wi) met a = wi * tempSteps + ti, b = a + 1,
    // c = a + tempSteps en d = c + 1 zijn dat (a, c, b) en (b, c, d).
    static std::vector<unsigned int> buildTriangleIndices(const WeatherSurfaceGrid& grid);

    // Waar de huidige instelling op het oppervlak ligt (voor het bolletje): interpoleert tussen de
    // rasterpunten en blijft binnen het raster als de waarden erbuiten vallen.
    static SurfaceVertex markerAt(const WeatherSurfaceGrid& grid, double tempC, double windKmh);

    // De verwachte eindtijd in seconden op een willekeurige plek van het oppervlak (niet alleen op een rasterpunt):
    // interpoleert tussen de vier rasterpunten eromheen en blijft binnen het raster. Geeft 0 bij een leeg raster.
    static double secondsAt(const WeatherSurfaceGrid& grid, double tempC, double windKmh);

    // Kleur bij een hoogte t van 0 tot 1: blauw (snel) via groen naar rood (traag). Waarden buiten 0..1
    // worden afgekapt.
    static void colorForHeight(float t, float& r, float& g, float& b);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WEATHERSURFACE_H
