#include "ui/MainWindow.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "ui/TodayTab.h"
#include "ui/WorkoutBuilderTab.h"
#include "ui/ZonesTab.h"
#include "ui/RaceSimulatorTab.h"
#include "ui/GearPrTab.h"
#include "ui/BuildWeatherTab.h"
#include "ui/RoutesJournalTab.h"
#include "ui/HardwareSyncTab.h"

namespace endurancehub {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      stack_(new QStackedWidget),
      pageTitleLabel_(new QLabel("Start")) {
    setWindowTitle("Endurance Hub — Connect");
    resize(1280, 820);

    applyGlobalStylesheet();

    auto* central = new QWidget;
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Linker donkere zijbalk (Garmin Connect-stijl)
    auto* sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 18, 0, 18);
    sideLayout->setSpacing(4);

    auto* brandHeader = new QWidget;
    auto* brandLayout = new QVBoxLayout(brandHeader);
    brandLayout->setContentsMargins(18, 4, 18, 16);
    brandLayout->setSpacing(2);

    auto* brandTitle = new QLabel("connect");
    brandTitle->setStyleSheet("color: #ffffff; font-size: 22px; font-weight: 800; letter-spacing: -0.5px;");
    auto* brandSub = new QLabel("Endurance Hub Pro");
    brandSub->setStyleSheet("color: #94a3b8; font-size: 11px;");

    brandLayout->addWidget(brandTitle);
    brandLayout->addWidget(brandSub);
    sideLayout->addWidget(brandHeader);

    auto* todayTab = new TodayTab;

    struct TabEntry {
        QString label;
        QString title;
        QWidget* widget;
    };

    std::vector<TabEntry> tabs = {
        {"Start", "In focus", todayTab},
        {"Workouts", "Workout-bouwer", new WorkoutBuilderTab},
        {"Training & Zones", "Training & Zones", new ZonesTab},
        {"Wedstrijdsimulator", "Wedstrijdsimulator", new RaceSimulatorTab},
        {"Uitrusting & PR's", "Uitrusting & PR's", new GearPrTab},
        {"Opbouw & Weer", "Opbouw & Weer", new BuildWeatherTab},
        {"Routes & Dagboek", "Routes & Dagboek", new RoutesJournalTab},
        {"Hardware & Sync", "Hardware & Sync", new HardwareSyncTab}
    };

    for (size_t i = 0; i < tabs.size(); ++i) {
        const int idx = static_cast<int>(i);

        auto* btn = new QPushButton(tabs[i].label);
        btn->setCheckable(true);
        btn->setMinimumHeight(42);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setObjectName("navButton");

        connect(btn, &QPushButton::clicked, this, [this, idx]() {
            selectTab(idx);
        });

        sideLayout->addWidget(btn);
        navButtons_.push_back(btn);
        pageTitles_.push_back(tabs[i].title);
        stack_->addWidget(tabs[i].widget);
    }

    sideLayout->addStretch();

    auto* sideFooter = new QLabel("Lokaal profiel • C++17 / Qt6");
    sideFooter->setStyleSheet("color: #64748b; font-size: 11px; padding: 0 18px;");
    sideLayout->addWidget(sideFooter);

    // Rechter werkruimte: bovenste balk + tabinhoud
    auto* rightArea = new QWidget;
    rightArea->setObjectName("rightArea");
    auto* rightLayout = new QVBoxLayout(rightArea);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    auto* topBar = new QFrame;
    topBar->setObjectName("topBar");
    topBar->setFixedHeight(52);
    auto* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(22, 0, 22, 0);

    pageTitleLabel_->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");
    auto* syncStatus = new QLabel("Lokaal klaar • Koppel Strava / ESP32 in Hardware & Sync");
    syncStatus->setStyleSheet("font-size: 12px; color: #64748b;");

    topLayout->addWidget(pageTitleLabel_);
    topLayout->addStretch();
    topLayout->addWidget(syncStatus);

    rightLayout->addWidget(topBar);
    rightLayout->addWidget(stack_, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(rightArea, 1);

    selectTab(0);

    // Slaapscore ingeven bij openen van de app
    QDialog sleepDialog(this);
    sleepDialog.setWindowTitle("Slaapscore ingeven");
    sleepDialog.setStyleSheet(
        "QDialog { background-color: #ffffff; color: #0f172a; }"
        "QLabel { color: #0f172a; font-size: 13px; }"
        "QSpinBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 10px; min-width: 110px; }");

    auto* form = new QFormLayout(&sleepDialog);
    form->setContentsMargins(18, 18, 18, 14);
    form->setSpacing(12);

    auto* sleepSpin = new QSpinBox(&sleepDialog);
    sleepSpin->setRange(0, 100);
    sleepSpin->setValue(75);
    sleepSpin->setSuffix(" / 100");

    auto* bbSpin = new QSpinBox(&sleepDialog);
    bbSpin->setRange(0, 100);
    bbSpin->setValue(70);
    bbSpin->setSuffix(" / 100");

    auto* soreSpin = new QSpinBox(&sleepDialog);
    soreSpin->setRange(1, 5);
    soreSpin->setValue(1);
    soreSpin->setSuffix(" / 5");

    form->addRow("Slaapscore:", sleepSpin);
    form->addRow("Body Battery:", bbSpin);
    form->addRow("Spierpijn:", soreSpin);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &sleepDialog);
    form->addWidget(btns);

    connect(btns, &QDialogButtonBox::accepted, &sleepDialog, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &sleepDialog, &QDialog::reject);

    if (sleepDialog.exec() == QDialog::Accepted) {
        todayTab->setRecoveryValues(bbSpin->value(), sleepSpin->value(), soreSpin->value());
    }
}

void MainWindow::selectTab(int index) {
    if (index < 0 || index >= stack_->count()) {
        return;
    }
    stack_->setCurrentIndex(index);
    if (index < static_cast<int>(pageTitles_.size())) {
        pageTitleLabel_->setText(pageTitles_[index]);
    }
    updateNavStyles();
}

void MainWindow::updateNavStyles() {
    const int current = stack_->currentIndex();
    for (size_t i = 0; i < navButtons_.size(); ++i) {
        const bool active = (static_cast<int>(i) == current);
        navButtons_[i]->setChecked(active);
        if (active) {
            navButtons_[i]->setStyleSheet(
                "QPushButton { background-color: #1e293b; color: #ffffff; border: none; "
                "border-left: 3px solid #007cc3; text-align: left; padding: 10px 18px; "
                "font-size: 13px; font-weight: 700; }");
        } else {
            navButtons_[i]->setStyleSheet(
                "QPushButton { background-color: transparent; color: #cbd5e1; border: none; "
                "border-left: 3px solid transparent; text-align: left; padding: 10px 18px; "
                "font-size: 13px; font-weight: 500; }"
                "QPushButton:hover { background-color: #1c1c1c; color: #ffffff; }");
        }
    }
}

void MainWindow::applyGlobalStylesheet() {
    if (!qApp) {
        return;
    }

    qApp->setStyleSheet(
        "QWidget { font-family: 'Segoe UI', Arial, sans-serif; color: #0f172a; }"
        "QFrame#sidebar { background-color: #141414; border: none; }"
        "QWidget#rightArea { background-color: #f4f6f9; }"
        "QFrame#topBar { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }"
        "QFrame.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }"
        "QLabel.cardTitle { font-size: 11px; font-weight: 800; letter-spacing: 0.6px; color: #475569; }"
        "QLabel.muted { color: #64748b; font-size: 12px; }"
        "QSlider::groove:horizontal { border: none; height: 6px; background: #e2e8f0; border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: #007cc3; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #ffffff; border: 2px solid #007cc3; "
        "width: 16px; height: 16px; margin: -6px 0; border-radius: 9px; }"
        "QSlider::handle:horizontal:hover { background: #e0f2fe; }"
        "QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 5px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }");
}

} // namespace endurancehub