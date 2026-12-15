#include "ui/MainWindow.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "engines/PsocLink.h"
#include "models/DataLocation.h"
#include "ui/buildweathertab.h"
#include "ui/garminUiHelper.h"
#include "ui/gearprtab.h"
#include "ui/hardwaresynctab.h"
#include "ui/racesimulatortab.h"
#include "ui/routesjournaltab.h"
#include "ui/TodayTab.h"
#include "ui/workoutbuildertab.h"
#include "ui/ZonesTab.h"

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

    auto* todayTab = new TodayTab(this);
    auto* workoutBuilderTab = new WorkoutBuilderTab;
    auto* zonesTab = new ZonesTab;
    auto* hardwareTab = new HardwareSyncTab;

    // Vereiste 52: useful usage of signals/slots
    // ZonesTab zendt het signal thresholdPaceChanged(double) uit in refresh(), telkens de gebruiker het
    // drempeltempo wijzigt. WorkoutBuilderTab::setThresholdPace(double) is de slot die daarop reageert: ze
    // past zones_ aan en tekent de workoutlijst en stapkaarten opnieuw, zodat "1 km in zone 4" meteen de
    // juiste tijd toont. De twee tabs kennen elkaar niet; enkel MainWindow koppelt ze, dus ze blijven
    // los van elkaar en ZonesTab kan zonder WorkoutBuilderTab gebruikt worden.
    // Afstand -> tijd in de workout-bouwer volgt het drempeltempo uit de Zones-tab
    connect(zonesTab, &ZonesTab::thresholdPaceChanged, workoutBuilderTab, &WorkoutBuilderTab::setThresholdPace);

    // De gereedheidsscore van de Start-tab gaat naar het PSoC-bord (RGB-LED, later het scherm). De tabs kennen
    // elkaar niet; enkel MainWindow koppelt ze, en zonder verbonden bord gebeurt er niets.
    connect(todayTab, &TodayTab::readinessChanged, hardwareTab->psocLink(), &PsocLink::sendReadiness);
    hardwareTab->psocLink()->sendReadiness(todayTab->readiness());   // beginscore, berekend voor de koppeling

    struct TabEntry {
        QString label;
        QString title;
        QWidget* widget;
    };

    // Vereiste 56: meaningful usage of a GUI (not just a screen that shows some text and a textfield)
    // De zijbalk met 8 knoppen schakelt via een QStackedWidget tussen 8 schermen die elk een eigen taak
    // uitvoeren: de gereedheidsmeter met back-to-back-advies (Start), de workout-bouwer met stapkaarten en
    // zoneprofiel (Workouts), de zonetabel (Training & Zones), de wedstrijdsimulator die op afstand, tempo,
    // temperatuur en wind herberekent, het slijtagebeheer van schoenen en PR's, de weekopbouw, de
    // routekaart met dagboek en de synchronisatie met Intervals.icu. De gebruiker voert gegevens in, de
    // engines rekenen en de resultaten worden grafisch getoond (meter, profielbalk, kaart, slijtagebalk).
    std::vector<TabEntry> tabs = {
        {"Start", "In focus", todayTab},
        {"Workouts", "Workout-bouwer", workoutBuilderTab},
        {"Training & Zones", "Training & Zones", zonesTab},
        {"Wedstrijdsimulator", "Wedstrijdsimulator", new RaceSimulatorTab},
        {"Uitrusting & PR's", "Uitrusting & PR's", new GearPrTab},
        {"Opbouw & Weer", "Opbouw & Weer", new BuildWeatherTab},
        {"Routes & Dagboek", "Routes & Dagboek", new RoutesJournalTab},
        {"Hardware & Sync", "Hardware & Sync", hardwareTab}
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
    syncStatus->setProperty("mutedText", true);

    topLayout->addWidget(pageTitleLabel_);
    topLayout->addStretch();
    topLayout->addWidget(syncStatus);

    // Demo-modus: een duidelijke balk, zodat nooit de indruk ontstaat dat verzonnen gegevens echt zijn.
    if (DataLocation::current().isDemo) {
        auto* demoBanner = new QLabel("DEMO-DATA: verzonnen gegevens, geen echte trainingen. "
                                      "Vul een eigen Intervals.icu-sleutel in bij Hardware & Sync om je eigen data te gebruiken.");
        demoBanner->setObjectName("demoBanner");
        demoBanner->setAlignment(Qt::AlignCenter);
        demoBanner->setWordWrap(true);
        rightLayout->addWidget(demoBanner);
    }

    rightLayout->addWidget(topBar);
    rightLayout->addWidget(stack_, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(rightArea, 1);

    selectTab(0);

    // Alleen om handmatige invoer vragen als er nog geen slaapdata van vandaag is
    QTimer::singleShot(150, this, [todayTab]() {
        if (todayTab && !todayTab->hasTodaySleepData()) {
            todayTab->checkAndPromptDailySleep();
        }
    });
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
    qApp->setStyleSheet(GarminUiHelper::appStyleSheet());
}

} // namespace endurancehub