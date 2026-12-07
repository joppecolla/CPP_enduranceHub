#include <QApplication>
#include <QStyleHints>
#include "ui/MainWindow.h"
#include "ui/GarminUiHelper.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // Altijd licht thema: anders neemt Qt de donkere modus van Windows over
    // voor alles wat niet in de stylesheet staat (bv. de kalender-pop-up).
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
    app.setStyleSheet(endurancehub::GarminUiHelper::appStyleSheet());
    endurancehub::MainWindow window;
    window.show();
    return app.exec();
}