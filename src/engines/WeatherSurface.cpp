#include "engines/WeatherSurface.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace endurancehub {

namespace {

// Hoogte van een tijd binnen het raster: 0 = snelste punt, 1 = traagste. Een plat raster geeft overal 0.
float normalizedHeight(const WeatherSurfaceGrid& grid, double seconds) {
    const double range = grid.maxSeconds - grid.minSeconds;
    if (range < 1e-9) {
        return 0.0f;
    }
    return static_cast<float>((seconds - grid.minSeconds) / range);
}

// Positie van een waarde op een as, als kommagetal van 0 tot steps - 1 (buiten het bereik vastgezet op de rand).
double axisPosition(double value, double minValue, double maxValue, int steps) {
    const double range = maxValue - minValue;
    if (range <= 0.0) {
        return 0.0;
    }
    return std::clamp((value - minValue) / range, 0.0, 1.0) * (steps - 1);
}

// Tijd op een plek van het raster, gegeven als kommagetal-posities (zie axisPosition): interpoleert tussen de
// vier rasterpunten eromheen.
double interpolateSeconds(const WeatherSurfaceGrid& grid, double tPos, double wPos) {
    const int t0 = std::min(static_cast<int>(std::floor(tPos)), grid.tempSteps - 2);
    const int w0 = std::min(static_cast<int>(std::floor(wPos)), grid.windSteps - 2);
    const double ft = tPos - t0;
    const double fw = wPos - w0;
    return grid.at(t0, w0) * (1.0 - ft) * (1.0 - fw) + grid.at(t0 + 1, w0) * ft * (1.0 - fw)
         + grid.at(t0, w0 + 1) * (1.0 - ft) * fw + grid.at(t0 + 1, w0 + 1) * ft * fw;
}

bool gridIsUsable(const WeatherSurfaceGrid& grid) {
    return grid.tempSteps >= 2 && grid.windSteps >= 2
        && grid.seconds.size() == static_cast<size_t>(grid.tempSteps) * grid.windSteps;
}

} // namespace

WeatherSurfaceGrid WeatherSurface::compute(const RaceSimulationInput& base,
                                           double tempMinC, double tempMaxC,
                                           double windMinKmh, double windMaxKmh,
                                           int tempSteps, int windSteps) {
    if (tempSteps < 2 || windSteps < 2) {
        throw std::invalid_argument("Een oppervlak heeft minstens 2 punten per as nodig");
    }
    if (tempMaxC < tempMinC || windMaxKmh < windMinKmh) {
        throw std::invalid_argument("Het maximum van een as mag niet kleiner zijn dan het minimum");
    }

    WeatherSurfaceGrid grid;
    grid.tempSteps = tempSteps;
    grid.windSteps = windSteps;
    grid.tempMinC = tempMinC;
    grid.tempMaxC = tempMaxC;
    grid.windMinKmh = windMinKmh;
    grid.windMaxKmh = windMaxKmh;
    grid.seconds.reserve(static_cast<size_t>(tempSteps) * windSteps);

    RaceSimulationInput input = base;
    input.windMode = WindDirectionMode::Headwind;   // anders doet de wind-as niets

    for (int wi = 0; wi < windSteps; ++wi) {
        input.windSpeedKmh = windMinKmh + (windMaxKmh - windMinKmh) * wi / (windSteps - 1);
        for (int ti = 0; ti < tempSteps; ++ti) {
            input.temperatureC = tempMinC + (tempMaxC - tempMinC) * ti / (tempSteps - 1);
            grid.seconds.push_back(RaceSimulatorEngine::simulate(input).estimatedTotalSeconds);
        }
    }

    grid.minSeconds = *std::min_element(grid.seconds.begin(), grid.seconds.end());
    grid.maxSeconds = *std::max_element(grid.seconds.begin(), grid.seconds.end());
    return grid;
}

std::vector<SurfaceVertex> WeatherSurface::buildVertices(const WeatherSurfaceGrid& grid) {
    std::vector<SurfaceVertex> vertices;
    if (!gridIsUsable(grid)) {
        return vertices;
    }
    vertices.reserve(grid.seconds.size());
    for (int wi = 0; wi < grid.windSteps; ++wi) {
        for (int ti = 0; ti < grid.tempSteps; ++ti) {
            SurfaceVertex v;
            v.x = static_cast<float>(-1.0 + 2.0 * ti / (grid.tempSteps - 1));
            v.z = static_cast<float>(-1.0 + 2.0 * wi / (grid.windSteps - 1));
            v.y = normalizedHeight(grid, grid.at(ti, wi));
            colorForHeight(v.y, v.r, v.g, v.b);
            vertices.push_back(v);
        }
    }
    return vertices;
}

std::vector<unsigned int> WeatherSurface::buildTriangleIndices(const WeatherSurfaceGrid& grid) {
    std::vector<unsigned int> indices;
    if (!gridIsUsable(grid)) {
        return indices;
    }
    indices.reserve(static_cast<size_t>(grid.tempSteps - 1) * (grid.windSteps - 1) * 6);
    for (int wi = 0; wi < grid.windSteps - 1; ++wi) {
        for (int ti = 0; ti < grid.tempSteps - 1; ++ti) {
            const unsigned int a = static_cast<unsigned int>(wi * grid.tempSteps + ti);
            const unsigned int b = a + 1;
            const unsigned int c = a + static_cast<unsigned int>(grid.tempSteps);
            const unsigned int d = c + 1;
            indices.insert(indices.end(), {a, c, b, b, c, d});
        }
    }
    return indices;
}

SurfaceVertex WeatherSurface::markerAt(const WeatherSurfaceGrid& grid, double tempC, double windKmh) {
    SurfaceVertex marker;
    if (!gridIsUsable(grid)) {
        return marker;
    }
    const double tPos = axisPosition(tempC, grid.tempMinC, grid.tempMaxC, grid.tempSteps);
    const double wPos = axisPosition(windKmh, grid.windMinKmh, grid.windMaxKmh, grid.windSteps);

    const double seconds = interpolateSeconds(grid, tPos, wPos);

    marker.x = static_cast<float>(-1.0 + 2.0 * tPos / (grid.tempSteps - 1));
    marker.z = static_cast<float>(-1.0 + 2.0 * wPos / (grid.windSteps - 1));
    marker.y = normalizedHeight(grid, seconds);
    colorForHeight(marker.y, marker.r, marker.g, marker.b);
    return marker;
}

double WeatherSurface::secondsAt(const WeatherSurfaceGrid& grid, double tempC, double windKmh) {
    if (!gridIsUsable(grid)) {
        return 0.0;
    }
    return interpolateSeconds(grid,
                              axisPosition(tempC, grid.tempMinC, grid.tempMaxC, grid.tempSteps),
                              axisPosition(windKmh, grid.windMinKmh, grid.windMaxKmh, grid.windSteps));
}

void WeatherSurface::colorForHeight(float t, float& r, float& g, float& b) {
    t = std::clamp(t, 0.0f, 1.0f);
    struct Rgb { float r, g, b; };
    const Rgb blue{0.2f, 0.6f, 1.0f};
    const Rgb green{0.3f, 0.8f, 0.3f};
    const Rgb red{0.9f, 0.2f, 0.2f};
    const Rgb& from = (t < 0.5f) ? blue : green;
    const Rgb& to = (t < 0.5f) ? green : red;
    const float f = (t < 0.5f) ? t / 0.5f : (t - 0.5f) / 0.5f;
    r = from.r + (to.r - from.r) * f;
    g = from.g + (to.g - from.g) * f;
    b = from.b + (to.b - from.b) * f;
}

} // namespace endurancehub
