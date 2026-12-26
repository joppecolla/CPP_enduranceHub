#include "engines/WeatherSurface.h"

namespace endurancehub {

// Nog niet geïmplementeerd: de tests in tests/test_weathersurface.cpp falen tot de volgende commit.

WeatherSurfaceGrid WeatherSurface::compute(const RaceSimulationInput&, double, double, double, double, int, int) {
    return WeatherSurfaceGrid();
}

std::vector<SurfaceVertex> WeatherSurface::buildVertices(const WeatherSurfaceGrid&) {
    return {};
}

std::vector<unsigned int> WeatherSurface::buildTriangleIndices(const WeatherSurfaceGrid&) {
    return {};
}

SurfaceVertex WeatherSurface::markerAt(const WeatherSurfaceGrid&, double, double) {
    return SurfaceVertex();
}

void WeatherSurface::colorForHeight(float, float& r, float& g, float& b) {
    r = g = b = 0.0f;
}

} // namespace endurancehub
