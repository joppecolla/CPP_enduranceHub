// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor WeatherSurface: de rekenlogica achter het 3D-weeroppervlak in de wedstrijdsimulator (Vereiste 57).
// Het oppervlak toont de verwachte eindtijd (hoogte) voor elke combinatie van temperatuur en tegenwind. Deze test is
// geschreven VOOR de implementatie: eerst een commit waarin hij faalt, daarna de commit met de code. De test gebruikt
// geen OpenGL: enkel de getallen die later getekend worden.
// Wat getest wordt, met het verwachte resultaat:
//  1. raster: 5 x 4 punten, de waarde op elk punt is exact RaceSimulatorEngine::simulate met tegenwind
//     (hoeken en een punt in het midden), min- en maxSeconds zijn het kleinste en grootste getal van het raster
//  2. het oppervlak gebruikt tegenwind, ook als de basisinvoer op "geen wind" staat: op windsnelheid 40 is de tijd
//     groter dan op windsnelheid 0
//  3. vorm: meer wind is nooit sneller, en boven 15 graden is warmer nooit sneller; tot en met 15 graden maakt de
//     temperatuur niets uit (de warmtefactor is daar 0)
//  4. hoekpunten: 1 per rasterpunt; x en z lopen van -1 tot 1 (punt (1, 2) van een 5 x 4 raster: x = -0,5, z = 1/3);
//     het snelste punt heeft y = 0 en het traagste y = 1; alle y liggen tussen 0 en 1
//  5. een plat raster (temperatuur -5 tot 10, windsnelheid 0 tot 0) geeft overal y = 0 en geen NaN
//  6. driehoeken: een raster van 3 x 2 punten geeft (3-1)*(2-1)*6 = 12 indices, exact
//     0,3,1, 1,3,4, 1,4,2, 2,4,5; een groter raster heeft (t-1)*(w-1)*6 indices, die allemaal kleiner zijn dan het
//     aantal hoekpunten
//  7. bolletje: op een rasterpunt gelijk aan dat hoekpunt; in het midden van een hokje is y het gemiddelde van de vier
//     hoeken; buiten het raster wordt het vastgezet op de rand
//  8. kleur: 0 = blauw (0,2 / 0,6 / 1,0), 0,5 = groen (0,3 / 0,8 / 0,3), 1 = rood (0,9 / 0,2 / 0,2), 0,25 zit precies
//     tussen blauw en groen, buiten 0..1 wordt afgekapt
// 10. tijd op een plek (nodig voor het label bij het bolletje): op een rasterpunt gelijk aan dat punt; in het midden
//     van een hokje het gemiddelde van de vier hoeken; buiten het raster vastgezet op de rand; leeg raster -> 0
//  9. ongeldige invoer -> std::invalid_argument: minder dan 2 punten op een as, een maximum kleiner dan het minimum
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "engines/WeatherSurface.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) < (tol))

template <typename F>
static bool throwsInvalidArgument(F&& call) {
    try { call(); } catch (const std::invalid_argument&) { return true; } catch (...) { return false; }
    return false;
}

static RaceSimulationInput baseInput() {
    RaceSimulationInput in;
    in.distanceKm = 10.0;
    in.basePaceSecPerKm = 290.0;
    in.windMode = WindDirectionMode::Calm;
    in.elevationGainM = 50;
    return in;
}

static double simulateHeadwind(double tempC, double windKmh) {
    RaceSimulationInput in = baseInput();
    in.temperatureC = tempC;
    in.windSpeedKmh = windKmh;
    in.windMode = WindDirectionMode::Headwind;
    return RaceSimulatorEngine::simulate(in).estimatedTotalSeconds;
}

int main() {
    // 1. Raster = simulate met tegenwind
    const WeatherSurfaceGrid grid = WeatherSurface::compute(baseInput(), 0.0, 40.0, 0.0, 30.0, 5, 4);
    CHECK(grid.tempSteps == 5);
    CHECK(grid.windSteps == 4);
    CHECK(grid.seconds.size() == 20);
    if (grid.seconds.size() == 20) {
        CHECK_NEAR(grid.at(0, 0), simulateHeadwind(0.0, 0.0), 1e-9);
        CHECK_NEAR(grid.at(4, 0), simulateHeadwind(40.0, 0.0), 1e-9);
        CHECK_NEAR(grid.at(0, 3), simulateHeadwind(0.0, 30.0), 1e-9);
        CHECK_NEAR(grid.at(4, 3), simulateHeadwind(40.0, 30.0), 1e-9);
        CHECK_NEAR(grid.at(2, 1), simulateHeadwind(20.0, 10.0), 1e-9);
        const double lo = *std::min_element(grid.seconds.begin(), grid.seconds.end());
        const double hi = *std::max_element(grid.seconds.begin(), grid.seconds.end());
        CHECK_NEAR(grid.minSeconds, lo, 1e-9);
        CHECK_NEAR(grid.maxSeconds, hi, 1e-9);
        CHECK(grid.maxSeconds > grid.minSeconds);
    }

    // 2. Altijd tegenwind, ook als de basisinvoer op "geen wind" staat
    {
        const WeatherSurfaceGrid g = WeatherSurface::compute(baseInput(), 10.0, 20.0, 0.0, 40.0, 3, 3);
        if (g.seconds.size() == 9) {
            CHECK(g.at(0, 2) > g.at(0, 0));
        } else {
            CHECK(false);
        }
    }

    // 3. Vorm van het oppervlak
    if (grid.seconds.size() == 20) {
        for (int ti = 0; ti < 5; ++ti)
            for (int wi = 1; wi < 4; ++wi)
                CHECK(grid.at(ti, wi) >= grid.at(ti, wi - 1) - 1e-9);   // meer wind: nooit sneller
        for (int wi = 0; wi < 4; ++wi)
            for (int ti = 1; ti < 5; ++ti)
                CHECK(grid.at(ti, wi) >= grid.at(ti - 1, wi) - 1e-9);   // warmer: nooit sneller
        // temperaturen 0, 10, 20, 30, 40: tot en met 15 graden geen verschil
        CHECK_NEAR(grid.at(0, 0), grid.at(1, 0), 1e-9);
        CHECK(grid.at(2, 0) > grid.at(1, 0));
    }

    // 4. Hoekpunten
    const std::vector<SurfaceVertex> verts = WeatherSurface::buildVertices(grid);
    CHECK(verts.size() == 20);
    if (verts.size() == 20) {
        const SurfaceVertex& v = verts[1 * 5 + 2];    // ti = 2, wi = 1
        CHECK_NEAR(v.x, 0.0, 1e-6);
        CHECK_NEAR(v.z, -1.0 / 3.0, 1e-6);
        const SurfaceVertex& w = verts[2 * 5 + 1];    // ti = 1, wi = 2
        CHECK_NEAR(w.x, -0.5, 1e-6);
        CHECK_NEAR(w.z, 1.0 / 3.0, 1e-6);
        CHECK_NEAR(verts[0].x, -1.0, 1e-6);
        CHECK_NEAR(verts[19].x, 1.0, 1e-6);
        CHECK_NEAR(verts[19].z, 1.0, 1e-6);
        float minY = 2.0f, maxY = -1.0f;
        for (const SurfaceVertex& p : verts) { minY = std::min(minY, p.y); maxY = std::max(maxY, p.y); }
        CHECK_NEAR(minY, 0.0, 1e-6);
        CHECK_NEAR(maxY, 1.0, 1e-6);
        CHECK_NEAR(verts[0].y, 0.0, 1e-6);     // koud en windstil is het snelste punt
        CHECK_NEAR(verts[19].y, 1.0, 1e-6);    // heet en veel wind is het traagste
    }

    // 5. Plat raster
    {
        const WeatherSurfaceGrid flat = WeatherSurface::compute(baseInput(), -5.0, 10.0, 0.0, 0.0, 3, 3);
        const std::vector<SurfaceVertex> fv = WeatherSurface::buildVertices(flat);
        CHECK(fv.size() == 9);
        for (const SurfaceVertex& p : fv) {
            CHECK(!std::isnan(p.y));
            CHECK_NEAR(p.y, 0.0, 1e-9);
        }
    }

    // 6. Driehoeken
    {
        const WeatherSurfaceGrid small = WeatherSurface::compute(baseInput(), 0.0, 30.0, 0.0, 10.0, 3, 2);
        const std::vector<unsigned int> idx = WeatherSurface::buildTriangleIndices(small);
        const std::vector<unsigned int> expected = {0, 3, 1, 1, 3, 4, 1, 4, 2, 2, 4, 5};
        CHECK(idx == expected);

        const std::vector<unsigned int> big = WeatherSurface::buildTriangleIndices(grid);
        CHECK(big.size() == static_cast<size_t>((5 - 1) * (4 - 1) * 6));
        for (unsigned int i : big) CHECK(i < 20u);
    }

    // 7. Bolletje
    if (verts.size() == 20) {
        const SurfaceVertex onPoint = WeatherSurface::markerAt(grid, 20.0, 10.0);   // ti = 2, wi = 1
        CHECK_NEAR(onPoint.x, verts[1 * 5 + 2].x, 1e-6);
        CHECK_NEAR(onPoint.y, verts[1 * 5 + 2].y, 1e-6);
        CHECK_NEAR(onPoint.z, verts[1 * 5 + 2].z, 1e-6);

        const SurfaceVertex mid = WeatherSurface::markerAt(grid, 15.0, 5.0);        // midden van hokje (1, 0)
        const float avg = (verts[0 * 5 + 1].y + verts[0 * 5 + 2].y + verts[1 * 5 + 1].y + verts[1 * 5 + 2].y) / 4.0f;
        CHECK_NEAR(mid.y, avg, 1e-5);
        CHECK_NEAR(mid.x, -0.25, 1e-6);

        const SurfaceVertex outside = WeatherSurface::markerAt(grid, 99.0, -5.0);
        CHECK_NEAR(outside.x, 1.0, 1e-6);
        CHECK_NEAR(outside.z, -1.0, 1e-6);
        CHECK_NEAR(outside.y, verts[0 * 5 + 4].y, 1e-6);
    }

    // 8. Kleur
    {
        float r = 0, g = 0, b = 0;
        WeatherSurface::colorForHeight(0.0f, r, g, b);
        CHECK_NEAR(r, 0.2, 1e-6); CHECK_NEAR(g, 0.6, 1e-6); CHECK_NEAR(b, 1.0, 1e-6);
        WeatherSurface::colorForHeight(0.5f, r, g, b);
        CHECK_NEAR(r, 0.3, 1e-6); CHECK_NEAR(g, 0.8, 1e-6); CHECK_NEAR(b, 0.3, 1e-6);
        WeatherSurface::colorForHeight(1.0f, r, g, b);
        CHECK_NEAR(r, 0.9, 1e-6); CHECK_NEAR(g, 0.2, 1e-6); CHECK_NEAR(b, 0.2, 1e-6);
        WeatherSurface::colorForHeight(0.25f, r, g, b);
        CHECK_NEAR(r, 0.25, 1e-6); CHECK_NEAR(g, 0.7, 1e-6); CHECK_NEAR(b, 0.65, 1e-6);
        WeatherSurface::colorForHeight(-3.0f, r, g, b);
        CHECK_NEAR(r, 0.2, 1e-6);
        WeatherSurface::colorForHeight(9.0f, r, g, b);
        CHECK_NEAR(r, 0.9, 1e-6);
    }

    // 10. Tijd op een plek
    {
        CHECK_NEAR(WeatherSurface::secondsAt(grid, 20.0, 10.0), grid.at(2, 1), 1e-9);
        CHECK_NEAR(WeatherSurface::secondsAt(grid, 0.0, 0.0), grid.at(0, 0), 1e-9);
        const double avg = (grid.at(1, 0) + grid.at(2, 0) + grid.at(1, 1) + grid.at(2, 1)) / 4.0;
        CHECK_NEAR(WeatherSurface::secondsAt(grid, 15.0, 5.0), avg, 1e-9);
        CHECK_NEAR(WeatherSurface::secondsAt(grid, 99.0, -5.0), grid.at(4, 0), 1e-9);
        CHECK_NEAR(WeatherSurface::secondsAt(grid, -50.0, 500.0), grid.at(0, 3), 1e-9);
        CHECK_NEAR(WeatherSurface::secondsAt(WeatherSurfaceGrid(), 10.0, 10.0), 0.0, 1e-9);
    }

    // 9. Ongeldige invoer
    CHECK(throwsInvalidArgument([] { WeatherSurface::compute(baseInput(), 0.0, 30.0, 0.0, 10.0, 1, 3); }));
    CHECK(throwsInvalidArgument([] { WeatherSurface::compute(baseInput(), 0.0, 30.0, 0.0, 10.0, 3, 1); }));
    CHECK(throwsInvalidArgument([] { WeatherSurface::compute(baseInput(), 30.0, 0.0, 0.0, 10.0, 3, 3); }));
    CHECK(throwsInvalidArgument([] { WeatherSurface::compute(baseInput(), 0.0, 30.0, 10.0, 0.0, 3, 3); }));

    if (failures == 0) {
        std::cout << "Alle WeatherSurface-tests geslaagd\n";
        return EXIT_SUCCESS;
    }
    std::cerr << failures << " controle(s) mislukt\n";
    return EXIT_FAILURE;
}
