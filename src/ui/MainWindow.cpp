#include "ui/MainWindow.h"

#include <QStatusBar>
#include <QTabWidget>

#include "engines/ZoneCalculator.h"
#include "ui/TodayTab.h"
#include "ui/ZonesTab.h"

namespace endurancehub {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Endurance Hub");
    resize(720, 420);

    auto* tabs = new QTabWidget;
    tabs->addTab(new TodayTab, "Today");
    auto* zonesTab = new ZonesTab;
    tabs->addTab(zonesTab, "Zones");
    setCentralWidget(tabs);

    // Lambda slot: show the new threshold pace in the status bar
    connect(zonesTab, &ZonesTab::thresholdPaceChanged, this, [this](double secPerKm) {
        statusBar()->showMessage(
            QString("Threshold pace: %1 /km").arg(QString::fromStdString(ZoneCalculator::formatPace(secPerKm))));
    });
}

} // namespace endurancehub
