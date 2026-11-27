#ifndef ENDURANCEHUB_TODAYTAB_H
#define ENDURANCEHUB_TODAYTAB_H

#include <QWidget>

class QLabel;
class QSpinBox;
class QSlider;

namespace endurancehub {

// "Today" tab: double session check based on readiness inputs
class TodayTab : public QWidget {
    Q_OBJECT
public:
    explicit TodayTab(QWidget* parent = nullptr);

private slots:
    void recalculate();

private:
    QSpinBox* gapHours_;
    QSlider* bodyBattery_;
    QSlider* sleepScore_;
    QSlider* soreness_;
    QLabel* result_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_TODAYTAB_H
