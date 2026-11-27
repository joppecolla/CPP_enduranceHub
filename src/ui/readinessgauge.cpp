#include "ui/ReadinessGauge.h"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QtGlobal>

namespace endurancehub {

ReadinessGauge::ReadinessGauge(QWidget* parent) : QWidget(parent) {
    setScore(70);
}

void ReadinessGauge::setScore(int score) {
    score_ = qBound(0, score, 100);
    if (score_ >= 70) {
        statusText_ = "OPTIMAL / READY";
    } else if (score_ >= 45) {
        statusText_ = "MODERATE";
    } else {
        statusText_ = "RECOVER";
    }
    update();
}

void ReadinessGauge::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int side = qMin(width(), height());
    const qreal penWidth = 14.0;
    const qreal margin = penWidth * 0.5 + 10.0;
    const qreal diameter = qMax(40.0, static_cast<qreal>(side) - 2.0 * margin);
    const qreal left = (width() - diameter) * 0.5;
    const qreal top = (height() - diameter) * 0.5;

    QRectF arcRect(left, top, diameter, diameter);

    // Achtergrondring
    QPen trackPen(QColor("#e2e8f0"), penWidth, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(trackPen);
    painter.drawArc(arcRect, 225 * 16, -270 * 16);

    // Actieve boogkleur op basis van score
    QColor activeColor("#22c55e");
    if (score_ < 45) {
        activeColor = QColor("#ef4444");
    } else if (score_ < 70) {
        activeColor = QColor("#f59e0b");
    }

    const int spanAngle = -static_cast<int>((static_cast<double>(score_) / 100.0) * 270.0 * 16.0);
    QPen progressPen(activeColor, penWidth, Qt::SolidLine, Qt::RoundCap);
    painter.setPen(progressPen);
    painter.drawArc(arcRect, 225 * 16, spanAngle);

    // Grote score in het midden
    QFont scoreFont = font();
    scoreFont.setPointSize(qMax(16, side / 6));
    scoreFont.setBold(true);
    painter.setFont(scoreFont);
    painter.setPen(QColor("#0f172a"));
    painter.drawText(arcRect.translated(0, -6), Qt::AlignCenter, QString::number(score_));

    // Ondertitel onder de score
    QFont subFont = font();
    subFont.setPointSize(8);
    subFont.setBold(true);
    painter.setFont(subFont);
    painter.setPen(activeColor);
    QRectF subRect(left, arcRect.center().y() + 12, diameter, 22);
    painter.drawText(subRect, Qt::AlignCenter, statusText_);
}

} // namespace endurancehub