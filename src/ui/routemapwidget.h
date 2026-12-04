#pragma once

#include <QString>
#include <QWidget>
#include <vector>

namespace endurancehub {

struct GpxTrackPoint {
    double lat = 0.0;
    double lon = 0.0;
    double ele = 0.0;
    bool hasEle = false;
};

class RouteMapWidget : public QWidget {
    Q_OBJECT

public:
    explicit RouteMapWidget(QWidget* parent = nullptr);

    void setRouteData(const QString& routeName,
                      double distanceKm,
                      double elevationGainM,
                      const QString& routeType,
                      const QString& gpxPath);
    void clearRoute();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    static std::vector<GpxTrackPoint> loadGpxTrack(const QString& filePath);

    QString routeName_;
    double distanceKm_ = 0.0;
    double elevationGainM_ = 0.0;
    QString routeType_;
    QString gpxPath_;
    std::vector<GpxTrackPoint> trackPoints_;
};

} // namespace endurancehub