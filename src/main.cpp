#include <QApplication>
#include "ui/MainWindow.h"
#include "ui/GarminUiHelper.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyleSheet(endurancehub::GarminUiHelper::appStyleSheet());
    endurancehub::MainWindow window;
    window.show();
    return app.exec();
}