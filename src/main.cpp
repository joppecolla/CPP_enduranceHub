#include <QApplication>

#include "ui/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    endurancehub::MainWindow window;
    window.show();
    return app.exec();
}
