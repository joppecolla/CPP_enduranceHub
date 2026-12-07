#include "ui/workoutprofilewidget.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace endurancehub {

WorkoutProfileWidget::WorkoutProfileWidget(QWidget* parent) : QWidget(parent) {
    setFixedHeight(64);
}

void WorkoutProfileWidget::setSegments(const std::vector<Segment>& segments) {
    segments_ = segments;
    update();
}

QColor WorkoutProfileWidget::colorFor(StepKind kind) {
    switch (kind) {
        case StepKind::Warmup: return QColor("#dc2626");
        case StepKind::Recovery: return QColor("#94a3b8");
        case StepKind::Rest: return QColor("#64748b");
        case StepKind::Cooldown: return QColor("#16a34a");
        case StepKind::Run:
        default: return QColor("#1976d2");
    }
}

void WorkoutProfileWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (segments_.empty()) {
        p.setPen(QColor("#94a3b8"));
        p.drawText(rect(), Qt::AlignCenter, "Voeg een stap toe om het profiel te zien");
        return;
    }

    double total = 0.0;
    for (const Segment& s : segments_) total += std::max(1.0, s.minutes);

    const double gap = 3.0;
    const double usable = std::max(10.0, width() - gap * (segments_.size() - 1));
    double x = 0.0;

    for (const Segment& s : segments_) {
        const double w = std::max(1.0, s.minutes) / total * usable;
        // Zone 1 = 40% hoogte, zone 5 = 100%
        const double h = height() * (0.25 + 0.15 * std::clamp(s.zone, 1, 5));
        const QRectF r(x, height() - h, w, h);

        QPainterPath path;
        path.addRoundedRect(r, 3, 3);
        QColor fill = colorFor(s.kind);
        if (!s.highlighted) fill.setAlpha(170);
        p.fillPath(path, fill);
        if (s.highlighted) {
            p.setPen(QPen(QColor("#0f172a"), 2.0));
            p.drawPath(path);
        }
        x += w + gap;
    }
}

} // namespace endurancehub
