#include <QApplication>
#include <QStyleHints>
#include "models/DemoDataGenerator.h"
#include "ui/MainWindow.h"
#include "ui/garminUiHelper.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Demo-modus: met het argument --demo (of zonder echte data) gebruikt de app verzonnen gegevens uit data/demo/.
    // De demo-map wordt bij elke start vernieuwd, zodat de datums kloppen met vandaag.
    if (app.arguments().contains("--demo")) {
        qputenv("ENDURANCEHUB_DEMO", "1");
    }
    endurancehub::DemoDataGenerator::refreshIfDemo(QDate::currentDate());

    // Altijd licht thema: anders neemt Qt de donkere modus van Windows over
    // voor alles wat niet in de stylesheet staat (bv. de kalender-pop-up).
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setStyleSheet(endurancehub::GarminUiHelper::appStyleSheet());
    endurancehub::MainWindow window;
    window.show();
    return app.exec();
}