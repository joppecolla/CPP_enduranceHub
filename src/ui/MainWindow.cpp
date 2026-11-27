#include "ui/MainWindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

#include "engines/ZoneCalculator.h"
#include "ui/TodayTab.h"
#include "ui/ZonesTab.h"

namespace endurancehub {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      navList_(new QListWidget),
      pages_(new QStackedWidget) {
    setWindowTitle("Endurance Hub");
    resize(920, 620);

    setStyleSheet(
        "QMainWindow { background-color: #0d1117; color: #e6edf3; }"
        "QFrame#sidebar { background-color: #131923; border-right: 1px solid #232d3f; }"
        "QLabel#brandTitle { font-size: 16px; font-weight: bold; color: #f8fafc; padding: 6px 4px; }"
        "QLabel#brandSub { font-size: 11px; color: #38bdf8; padding: 0 4px 10px 4px; }"
        "QListWidget#navList { background-color: transparent; border: none; outline: none; font-size: 13px; }"
        "QListWidget#navList::item { color: #94a3b8; padding: 10px 14px; border-radius: 8px; margin: 2px 6px; }"
        "QListWidget#navList::item:hover { background-color: #1b2434; color: #e2e8f0; }"
        "QListWidget#navList::item:selected { background-color: #1d4ed8; color: #ffffff; font-weight: bold; }"
        "QFrame.card { background-color: #141b26; border: 1px solid #232d3f; border-radius: 12px; }"
        "QLabel.cardTitle { font-size: 12px; font-weight: bold; letter-spacing: 0.5px; color: #93c5fd; }"
        "QLabel.muted { color: #94a3b8; font-size: 12px; }"
        "QComboBox, QSpinBox, QTimeEdit { background-color: #0d121a; color: #f8fafc; border: 1px solid #2e3b52;"
        "  border-radius: 6px; padding: 5px 8px; }"
        "QComboBox:focus, QSpinBox:focus, QTimeEdit:focus { border-color: #38bdf8; }"
        "QSlider::groove:horizontal { height: 6px; background: #243044; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #38bdf8; width: 16px; height: 16px; margin: -5px 0; border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: #2563eb; border-radius: 3px; }"
        "QProgressBar { background-color: #0d121a; border: 1px solid #243044; border-radius: 5px;"
        "  height: 8px; text-align: right; color: #cbd5e1; font-size: 11px; }"
        "QProgressBar::chunk { background-color: #38bdf8; border-radius: 4px; }"
        "QTableWidget { background-color: #0d121a; alternate-background-color: #131a26; color: #e6edf3;"
        "  gridline-color: #232d3f; border: 1px solid #232d3f; border-radius: 8px; }"
        "QHeaderView::section { background-color: #192231; color: #bae6fd; font-weight: bold;"
        "  padding: 7px; border: none; border-bottom: 1px solid #2c3a52; }"
        "QStatusBar { background-color: #0b0f15; color: #93c5fd; border-top: 1px solid #232d3f; }"
    );

    auto* sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(190);

    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(10, 14, 10, 14);
    sideLayout->setSpacing(4);

    auto* brandTitle = new QLabel("ENDURANCE HUB");
    brandTitle->setObjectName("brandTitle");
    auto* brandSub = new QLabel("GARMIN-STYLE PERFORMANCE");
    brandSub->setObjectName("brandSub");

    navList_->setObjectName("navList");
    navList_->addItem(new QListWidgetItem("Today & Readiness"));
    navList_->addItem(new QListWidgetItem("Training Zones"));
    navList_->setCurrentRow(0);

    sideLayout->addWidget(brandTitle);
    sideLayout->addWidget(brandSub);
    sideLayout->addWidget(navList_);
    sideLayout->addStretch();

    pages_->addWidget(new TodayTab);
    auto* zonesTab = new ZonesTab;
    pages_->addWidget(zonesTab);

    auto* central = new QWidget;
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(pages_, 1);
    setCentralWidget(central);

    connect(navList_, &QListWidget::currentRowChanged, pages_, &QStackedWidget::setCurrentIndex);

    // Vereiste 52: useful usage of signals/slots
    // Wanneer de threshold pace in ZonesTab verandert, stuurt ZonesTab een signaal uit dat
    // MainWindow oppakt om de statusbalk live te updaten zonder directe koppeling tussen de tabs.
    connect(zonesTab, &ZonesTab::thresholdPaceChanged, this, [this](double secPerKm) {
        statusBar()->showMessage(
            QString("Threshold pace: %1 /km").arg(QString::fromStdString(ZoneCalculator::formatPace(secPerKm))));
    });
}

} // namespace endurancehub