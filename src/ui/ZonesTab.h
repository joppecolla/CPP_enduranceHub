#ifndef ENDURANCEHUB_ZONESTAB_H
#define ENDURANCEHUB_ZONESTAB_H

#include <QWidget>

#include "engines/ZoneCalculator.h"

class QTimeEdit;
class QTableWidget;

namespace endurancehub {

// Vereiste 51: useful Qt class (self made)
// ZonesTab is een eigen Qt-widget (erft van QWidget) die de threshold pace invoert, de zones
// laat berekenen door ZoneCalculator en als tabel toont. Door dit als aparte klasse te bouwen
// blijft MainWindow klein en kan het tabblad onafhankelijk getest en uitgebreid worden.
class ZonesTab : public QWidget {
    Q_OBJECT
public:
    explicit ZonesTab(QWidget* parent = nullptr);

signals:
    // Vereiste 52: useful usage of signals/slots
    // Dit signal meldt aan de rest van de app (bv. wedstrijdsimulator) dat de threshold pace
    // gewijzigd is, zonder dat ZonesTab die andere klassen moet kennen (losse koppeling).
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
