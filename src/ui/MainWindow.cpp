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

namespace {
QWidget* makeComingSoonPage(const QString& title, const QString& subtitle, const QString& plannedFeatures) {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* header = new QLabel(title);
    header->setStyleSheet("font-size: 20px; font-weight: bold; color: #0f172a;");

    auto* card = new QFrame;
    card->setProperty("class", "card");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 18, 20, 18);
    cardLayout->setSpacing(8);

    auto* sub = new QLabel(subtitle);
    sub->setStyleSheet("font-size: 14px; font-weight: bold; color: #007cc3;");

    auto* desc = new QLabel(plannedFeatures);
    desc->setWordWrap(true);
    desc->setStyleSheet("font-size: 13px; color: #475569; line-height: 1.4;");

    cardLayout->addWidget(sub);
    cardLayout->addWidget(desc);

    layout->addWidget(header);
    layout->addWidget(card);
    layout->addStretch();
    return page;
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    navList_(new QListWidget),
    pages_(new QStackedWidget) {
    setWindowTitle("Endurance Hub — Connect");
    resize(1120, 700);

    // Garmin Connect-look: zwarte zijbalk links (#141414), strak wit/lichtgrijs rechts (#f4f6f9)
    setStyleSheet(
        "QMainWindow { background-color: #f4f6f9; color: #0f172a; }"
        "QFrame#sidebar { background-color: #141414; border: none; }"
        "QLabel#brandTitle { font-size: 20px; font-weight: bold; color: #ffffff; letter-spacing: 0.5px; padding: 4px 10px 0 10px; }"
        "QLabel#brandSub { font-size: 11px; color: #9ca3af; padding: 0 10px 14px 10px; }"
        "QFrame#sideDivider { background-color: #2a2a2a; max-height: 1px; margin: 6px 10px; }"
        "QListWidget#navList { background-color: transparent; border: none; outline: none; font-size: 13px; }"
        "QListWidget#navList::item { color: #d1d5db; padding: 11px 14px; border-left: 3px solid transparent; margin: 1px 0; }"
        "QListWidget#navList::item:hover { background-color: #222222; color: #ffffff; }"
        "QListWidget#navList::item:selected { background-color: #1f2937; color: #ffffff; font-weight: bold; border-left: 3px solid #007cc3; }"
        "QFrame#topHeader { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }"
        "QLabel#topHeaderTitle { font-size: 15px; font-weight: bold; color: #0f172a; }"
        "QLabel#syncLabel { font-size: 12px; color: #64748b; }"
        "QFrame.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }"
        "QLabel.cardTitle { font-size: 13px; font-weight: bold; color: #0f172a; }"
        "QLabel.muted { color: #64748b; font-size: 12px; }"
        "QLabel.bigMetric { font-size: 28px; font-weight: bold; color: #0f172a; }"
        "QLabel { color: #1e293b; }"
        "QComboBox, QSpinBox, QTimeEdit, QDoubleSpinBox, QLineEdit { background-color: #ffffff; color: #0f172a;"
        "  border: 1px solid #cbd5e1; border-radius: 6px; padding: 5px 8px; }"
        "QComboBox:focus, QSpinBox:focus, QTimeEdit:focus, QDoubleSpinBox:focus, QLineEdit:focus { border-color: #007cc3; }"
        "QPushButton { background-color: #007cc3; color: #ffffff; font-weight: bold; border: none;"
        "  border-radius: 6px; padding: 7px 14px; }"
        "QPushButton:hover { background-color: #0066a1; }"
        "QSlider::groove:horizontal { height: 6px; background: #e2e8f0; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: #007cc3; width: 16px; height: 16px; margin: -5px 0; border-radius: 8px; }"
        "QSlider::sub-page:horizontal { background: #007cc3; border-radius: 3px; }"
        "QProgressBar { background-color: #e2e8f0; border: none; border-radius: 4px; height: 8px; }"
        "QProgressBar::chunk { background-color: #007cc3; border-radius: 4px; }"
        "QTableWidget { background-color: #ffffff; alternate-background-color: #f8fafc; color: #0f172a;"
        "  gridline-color: #e2e8f0; border: 1px solid #e2e8f0; border-radius: 8px; }"
        "QHeaderView::section { background-color: #f1f5f9; color: #0f172a; font-weight: bold;"
        "  padding: 8px; border: none; border-bottom: 1px solid #cbd5e1; }"
        "QStatusBar { background-color: #ffffff; color: #475569; border-top: 1px solid #e2e8f0; }"
        "QComboBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1;"
        "  border-radius: 6px; padding: 6px 10px; min-height: 22px; }"
        "QComboBox:hover { border-color: #94a3b8; }"
        "QComboBox:focus, QComboBox:on { border-color: #007cc3; }"
        "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 26px;"
        "  border-left: 1px solid #e2e8f0; background-color: #f8fafc;"
        "  border-top-right-radius: 6px; border-bottom-right-radius: 6px; }"
        "QComboBox QAbstractItemView { background-color: #ffffff; color: #0f172a;"
        "  border: 1px solid #cbd5e1; selection-background-color: #007cc3;"
        "  selection-color: #ffffff; outline: none; padding: 4px; }"
        "QComboBox QAbstractItemView::item { min-height: 28px; padding: 4px 8px; color: #0f172a; }"
        "QComboBox QAbstractItemView::item:hover { background-color: #e0f2fe; color: #0f172a; }"
        "QComboBox QAbstractItemView::item:selected { background-color: #007cc3; color: #ffffff; }"
        "QSpinBox, QTimeEdit, QDoubleSpinBox, QLineEdit { background-color: #ffffff; color: #0f172a;"
        "  border: 1px solid #cbd5e1; border-radius: 6px; padding: 5px 8px; min-height: 20px; }"
        "QSpinBox:hover, QTimeEdit:hover, QDoubleSpinBox:hover, QLineEdit:hover { border-color: #94a3b8; }"
        "QSpinBox:focus, QTimeEdit:focus, QDoubleSpinBox:focus, QLineEdit:focus { border-color: #007cc3; }"
        );

    // Linker zwarte Garmin Connect zijbalk
    auto* sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(215);

    auto* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 16, 0, 16);
    sideLayout->setSpacing(4);

    auto* brandTitle = new QLabel("connect");
    brandTitle->setObjectName("brandTitle");
    auto* brandSub = new QLabel("Endurance Hub Pro");
    brandSub->setObjectName("brandSub");

    auto* divider = new QFrame;
    divider->setObjectName("sideDivider");

    navList_->setObjectName("navList");
    navList_->addItem(new QListWidgetItem("Start"));
    navList_->addItem(new QListWidgetItem("Training & Zones"));
    navList_->addItem(new QListWidgetItem("Wedstrijdsimulator"));
    navList_->addItem(new QListWidgetItem("Uitrusting & PR's"));
    navList_->addItem(new QListWidgetItem("Opbouw & Weer"));
    navList_->addItem(new QListWidgetItem("Routes & Dagboek"));
    navList_->addItem(new QListWidgetItem("Hardware & Sync"));
    navList_->setCurrentRow(0);

    sideLayout->addWidget(brandTitle);
    sideLayout->addWidget(brandSub);
    sideLayout->addWidget(divider);
    sideLayout->addSpacing(6);
    sideLayout->addWidget(navList_);
    sideLayout->addStretch();

    // Witte topbar rechts boven het dashboard
    auto* topHeader = new QFrame;
    topHeader->setObjectName("topHeader");
    topHeader->setFixedHeight(48);
    auto* topHeaderLayout = new QHBoxLayout(topHeader);
    topHeaderLayout->setContentsMargins(20, 0, 20, 0);

    auto* sectionTitle = new QLabel("In focus");
    sectionTitle->setObjectName("topHeaderTitle");
    auto* syncLabel = new QLabel("Lokaal klaar • Koppel Strava / ESP32 in Hardware & Sync");
    syncLabel->setObjectName("syncLabel");

    topHeaderLayout->addWidget(sectionTitle);
    topHeaderLayout->addStretch();
    topHeaderLayout->addWidget(syncLabel);

    // Pagina's koppelen aan de zijbalk
    pages_->addWidget(new TodayTab);
    auto* zonesTab = new ZonesTab;
    pages_->addWidget(zonesTab);
    pages_->addWidget(makeComingSoonPage(
        "Wedstrijdsimulator",
        "Stap 2 in planning — Weer, wind & hoogtemeters",
        "Hier bereken je je realistische eindtijd en richttempo per kilometer bij verschillende "
        "temperaturen, wind en hoogtemeters (bv. vlakke 10 km vs. zware beklimming)."));
    pages_->addWidget(makeComingSoonPage(
        "Uitrusting & Persoonlijke Records",
        "Stap 3 in planning — Schoenen-kilometers & PR's (met File-I/O & Repository<T>)",
        "Houd per paar loopschoenen de gelopen kilometers en slijtage bij, en beheer je PR's op "
        "5K, 10K, 15K, halve marathon en marathon."));
    pages_->addWidget(makeComingSoonPage(
        "Opbouw & Weer-analyse",
        "Stap 4 in planning — Weekvolume (ACWR) & Hartslag vs. Temperatuur",
        "Bekijk je wekelijkse kilometers, opbouwratio en hoe je hartslag reageert op warmte of kou."));
    pages_->addWidget(makeComingSoonPage(
        "Routes & Trainingsdagboek",
        "Stap 5 in planning — 10 km Route-matcher & Gevoelslogboek",
        "Zoek direct een eerder gelopen rondje rond jouw doelafstand en noteer hoe je benen en herstel voelden."));
    pages_->addWidget(makeComingSoonPage(
        "Hardware & Sync (Strava / Nachtkastje)",
        "Stap 6 in planning — Externe library, Threads & UART-koppeling",
        "Importeer activiteiten via Strava/CSV op een achtergrond-thread en stuur je readiness-kleur "
        "naar een ESP32-module op je nachtkastje."));

    auto* rightPane = new QWidget;
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);
    rightLayout->addWidget(topHeader);
    rightLayout->addWidget(pages_, 1);

    auto* central = new QWidget;
    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(rightPane, 1);
    setCentralWidget(central);

    connect(navList_, &QListWidget::currentRowChanged, this, [this, sectionTitle](int row) {
        pages_->setCurrentIndex(row);
        if (auto* item = navList_->item(row)) {
            sectionTitle->setText(row == 0 ? "In focus" : item->text());
        }
    });

    // Vereiste 52: useful usage of signals/slots
    // Wanneer de threshold pace in ZonesTab verandert, stuurt ZonesTab een signaal uit dat
    // MainWindow oppakt om de statusbalk live te updaten zonder directe koppeling tussen de tabs.
    connect(zonesTab, &ZonesTab::thresholdPaceChanged, this, [this](double secPerKm) {
        statusBar()->showMessage(
            QString("Threshold pace: %1 /km").arg(QString::fromStdString(ZoneCalculator::formatPace(secPerKm))));
    });
}

} // namespace endurancehub