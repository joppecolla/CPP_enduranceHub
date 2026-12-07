#ifndef ENDURANCEHUB_WORKOUTPROFILEWIDGET_H
#define ENDURANCEHUB_WORKOUTPROFILEWIDGET_H

#include <QColor>
#include <QWidget>
#include <vector>

#include "models/WorkoutPlan.h"

namespace endurancehub {

// Intensiteitsprofiel bovenaan de workout-bouwer: breedte = duur, hoogte = zone.
class WorkoutProfileWidget : public QWidget {
public:
    struct Segment {
        double minutes = 0.0;
        int zone = 1;
        StepKind kind = StepKind::Run;
        bool highlighted = false;
    };

    explicit WorkoutProfileWidget(QWidget* parent = nullptr);

    void setSegments(const std::vector<Segment>& segments);

    // Kleur per staptype, ook gebruikt voor de streep links op de stapkaarten.
    static QColor colorFor(StepKind kind);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<Segment> segments_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTPROFILEWIDGET_H
