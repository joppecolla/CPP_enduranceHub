#include "ui/RouteMapWidget.h"

#include <QFile>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QXmlStreamReader>
#include <algorithm>
#include <cmath>

namespace endurancehub {

RouteMapWidget::RouteMapWidget(QWidget* parent)
    : QWidget(parent) {
    setMinimumHeight(210);
}

void RouteMapWidget::setRouteData(const QString& routeName,
                                 double distanceKm,
                                 double elevationGainM,
                                 const QString& routeType,
                                 const QString& gpxPath) {
    routeName_ = routeName;
    distanceKm_ = distanceKm;
    elevationGainM_ = elevationGainM;
    routeType_ = routeType;
    gpxPath_ = gpxPath;
    trackPoints_ = gpxPath_.isEmpty() ? std::vector<GpxTrackPoint>{} : loadGpxTrack(gpxPath_);
    update();
}

void RouteMapWidget::clearRoute() {
    routeName_.clear();
    distanceKm_ = 0.0;
    elevationGainM_ = 0.0;
    routeType_.clear();
    gpxPath_.clear();
    trackPoints_.clear();
    update();
}

std::vector<GpxTrackPoint> RouteMapWidget::loadGpxTrack(const QString& filePath) {
    std::vector<GpxTrackPoint> pts;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return pts;
    }

    QXmlStreamReader xml(&file);
    bool inTrkpt = false;
    GpxTrackPoint cur;
    bool validPt = false;

    while (!xml.atEnd() && !xml.hasError()) {
        const QXmlStreamReader::TokenType tok = xml.readNext();
        if (tok == QXmlStreamReader::StartElement) {
            const QString name = xml.name().toString();
            if (name == "trkpt") {
                inTrkpt = true;
                cur = GpxTrackPoint{};
                bool okLat = false;
                bool okLon = false;
                cur.lat = xml.attributes().value("lat").toString().toDouble(&okLat);
                cur.lon = xml.attributes().value("lon").toString().toDouble(&okLon);
                validPt = (okLat && okLon);
            } else if (name == "ele" && inTrkpt) {
                bool okEle = false;
                const double e = xml.readElementText().trimmed().toDouble(&okEle);
                if (okEle) {
                    cur.ele = e;
                    cur.hasEle = true;
                }
            }
        } else if (tok == QXmlStreamReader::EndElement && xml.name().toString() == "trkpt") {
            if (validPt) {
                pts.push_back(cur);
            }
            inTrkpt = false;
            validPt = false;
        }
    }
    return pts;
}

void RouteMapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = rect().adjusted(1, 1, -1, -1);
    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.setBrush(QColor("#f8fafc"));
    p.drawRoundedRect(bounds, 8.0, 8.0);

    // Subtiel kaart-/profielraster
    p.setPen(QPen(QColor("#e2e8f0"), 1.0, Qt::DotLine));
    const int cols = 6;
    const int rows = 4;
    for (int c = 1; c < cols; ++c) {
        const qreal x = bounds.left() + (bounds.width() * c) / cols;
        p.drawLine(QPointF(x, bounds.top() + 8), QPointF(x, bounds.bottom() - 8));
    }
    for (int r = 1; r < rows; ++r) {
        const qreal y = bounds.top() + (bounds.height() * r) / rows;
        p.drawLine(QPointF(bounds.left() + 8, y), QPointF(bounds.right() - 8, y));
    }

    if (routeName_.isEmpty() && trackPoints_.empty()) {
        p.setPen(QColor("#64748b"));
        p.drawText(bounds.adjusted(16, 16, -16, -16),
                   Qt::AlignCenter,
                   "Selecteer een gematchte route om het parcours te bekijken.");
        return;
    }

    const QRectF drawArea = bounds.adjusted(26, 30, -26, -28);

    // Koptekst op het canvas
    p.setPen(QColor("#0f172a"));
    QFont titleFont = font();
    titleFont.setBold(true);
    p.setFont(titleFont);
    p.drawText(QRectF(bounds.left() + 14, bounds.top() + 8, bounds.width() - 28, 18),
               Qt::AlignLeft | Qt::AlignVCenter,
               routeName_);

    QFont normalFont = font();
    normalFont.setBold(false);
    p.setFont(normalFont);

    if (trackPoints_.size() >= 2) {
        // Echte GPS-track (lat/lon) tekenen met aspect-behoud
        double minLat = trackPoints_[0].lat;
        double maxLat = trackPoints_[0].lat;
        double minLon = trackPoints_[0].lon;
        double maxLon = trackPoints_[0].lon;

        for (const auto& pt : trackPoints_) {
            minLat = std::min(minLat, pt.lat);
            maxLat = std::max(maxLat, pt.lat);
            minLon = std::min(minLon, pt.lon);
            maxLon = std::max(maxLon, pt.lon);
        }

        const double latScale = std::cos(((minLat + maxLat) * 0.5) * (3.14159265358979323846 / 180.0));
        const double spanX = std::max(1e-7, (maxLon - minLon) * std::max(0.2, latScale));
        const double spanY = std::max(1e-7, maxLat - minLat);

        const double scale = std::min(drawArea.width() / spanX, drawArea.height() / spanY);
        const double usedW = spanX * scale;
        const double usedH = spanY * scale;
        const double offsetX = drawArea.left() + (drawArea.width() - usedW) * 0.5;
        const double offsetY = drawArea.top() + (drawArea.height() - usedH) * 0.5;

        auto toScreen = [&](const GpxTrackPoint& pt) -> QPointF {
            const double x = offsetX + (pt.lon - minLon) * std::max(0.2, latScale) * scale;
            const double y = offsetY + (maxLat - pt.lat) * scale;
            return QPointF(x, y);
        };

        QPainterPath path;
        const QPointF firstPt = toScreen(trackPoints_.front());
        path.moveTo(firstPt);
        for (std::size_t i = 1; i < trackPoints_.size(); ++i) {
            path.lineTo(toScreen(trackPoints_[i]));
        }

        p.setPen(QPen(QColor("#007cc3"), 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);

        const QPointF lastPt = toScreen(trackPoints_.back());

        // Startpunt (groen)
        p.setPen(QPen(Qt::white, 1.5));
        p.setBrush(QColor("#16a34a"));
        p.drawEllipse(firstPt, 6.0, 6.0);

        // Eindpunt (rood)
        p.setBrush(QColor("#dc2626"));
        p.drawEllipse(lastPt, 6.0, 6.0);

        p.setPen(QColor("#334155"));
        p.drawText(QRectF(bounds.left() + 14, bounds.bottom() - 22, bounds.width() - 28, 18),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("GPS-parcours (%1 punten) • Groen = Start • Rood = Finish").arg(trackPoints_.size()));
    } else {
        // Geen GPX-punten aanwezig (bijv. Intervals.icu route): teken parcours- en hoogteprofiel
        QPainterPath linePath;
        QPainterPath areaPath;

        const int samples = 36;
        const double klimFactor = std::clamp(elevationGainM_ / std::max(1.0, distanceKm_ * 35.0), 0.15, 1.0);

        for (int i = 0; i <= samples; ++i) {
            const double t = static_cast<double>(i) / samples;
            const double x = drawArea.left() + t * drawArea.width();
            const double wave = 0.55 +
                                0.25 * klimFactor * std::sin(t * 3.14159265358979323846 * 2.0) +
                                0.12 * klimFactor * std::cos(t * 3.14159265358979323846 * 5.0);
            const double clampedWave = std::clamp(wave, 0.1, 0.9);
            const double y = drawArea.bottom() - clampedWave * drawArea.height();

            if (i == 0) {
                linePath.moveTo(x, y);
                areaPath.moveTo(x, drawArea.bottom());
                areaPath.lineTo(x, y);
            } else {
                linePath.lineTo(x, y);
                areaPath.lineTo(x, y);
            }
        }
        areaPath.lineTo(drawArea.right(), drawArea.bottom());
        areaPath.closeSubpath();

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 124, 195, 36));
        p.drawPath(areaPath);

        p.setPen(QPen(QColor("#007cc3"), 2.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(linePath);

        p.setPen(QColor("#334155"));
        p.drawText(QRectF(bounds.left() + 14, bounds.bottom() - 22, bounds.width() - 28, 18),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("Geen GPS-punten in sync (%1) — klik 'Koppel GPX' voor de exacte kaartlijn • 0 km → %2 km")
                       .arg(routeType_.isEmpty() ? QStringLiteral("Route") : routeType_)
                       .arg(distanceKm_, 0, 'f', 1));
    }
}

} // namespace endurancehub