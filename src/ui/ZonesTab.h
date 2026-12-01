#ifndef ENDURANCEHUB_ZONESTAB_H
#define ENDURANCEHUB_ZONESTAB_H

#include <QWidget>

#include "engines/ZoneCalculator.h"

class QTableWidget;
class QTimeEdit;

namespace endurancehub {

class ZonesTab : public QWidget {
    Q_OBJECT
public:
    explicit ZonesTab(QWidget* parent = nullptr);

signals:
    void thresholdPaceChanged(double secPerKm);

private slots:
    void refresh();

private:
    QTimeEdit* threshold_;
    QTableWidget* table_;
    ZoneCalculator calculator_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_ZONESTAB_H