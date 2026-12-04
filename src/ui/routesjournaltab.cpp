#include "ui/RoutesJournalTab.h"

#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QTextEdit>
#include <QTextStream>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "ui/GarminUiHelper.h"
#include "ui/RouteMapWidget.h"

namespace endurancehub {

namespace {

QString sanitizeJournalField(const QString& input) {
    QString out = input;
    out.replace('|', '/');
    out.replace('\r', ' ');
    out.replace('\n', " • ");
    return out.trimmed();
}

} // namespace

QString JournalEntry::summaryLine() const {
    const QString d = dateStr.isEmpty() ? QDate::currentDate().toString("yyyy-MM-dd") : dateStr;
    const QString title = sessionTitle.isEmpty() ? QStringLiteral("Trainingssessie") : sessionTitle;
    const QString comp = componentType.isEmpty() ? QStringLiteral("Kern") : componentType;
    QString line = QString("%1 — %2 [%3] • RPE %4/10")
                       .arg(d)
                       .arg(title)
                       .arg(comp)
                       .arg(rpe);
    if (!feeling.isEmpty()) {
        line += QString(" • %1").arg(feeling);
    }
    if (!matchedRoute.isEmpty() && matchedRoute != QStringLiteral("Geen route gekoppeld")) {
        line += QString(" • Route: %1").arg(matchedRoute);
    }
    return line;
}

RoutesJournalTab::RoutesJournalTab(QWidget* parent)
    : QWidget(parent),
    targetDistSpin_(GarminUiHelper::makeDoubleSpinBox(0.0, 250.0, 10.0, 1, 0.5, " km", 125)),
    marginKmSpin_(GarminUiHelper::makeDoubleSpinBox(0.0, 50.0, 2.0, 1, 0.5, " km", 125)),
    maxElevSpin_(GarminUiHelper::makeSpinBox(0, 5000, 350, " m", 125)),
    routeTypeFilterCombo_(GarminUiHelper::makeComboBox(
        {"Alle types", "Weg / Duur", "Trail", "Trail / Klim", "Fiets", "Wandeling"}, 165)),
    reloadRoutesBtn_(GarminUiHelper::makeSecondaryButton("Herlaad routes")),
    matchRoutesBtn_(GarminUiHelper::makePrimaryButton("Match routes")),
    attachGpxBtn_(GarminUiHelper::makeSecondaryButton("Koppel GPX")),
    matchedRoutesList_(GarminUiHelper::makeListWidget(125)),
    routeMatchSummaryLbl_(new QLabel("Nog geen route-matching uitgevoerd.")),
    routeProfileLbl_(new QLabel("Klik op een gematchte route om het verloop en profiel te bekijken.")),
    routeMapWidget_(new RouteMapWidget),
    sessionTitleEdit_(GarminUiHelper::makeLineEdit("Bijv. Duurloop of drempelblok", 220)),
    componentCombo_(GarminUiHelper::makeComboBox(
        {"Opwarming", "Kern", "Interval / Drempel", "Cooling-down", "Kracht / Mobiliteit"}, 175)),
    routeLinkCombo_(GarminUiHelper::makeComboBox({"Geen route gekoppeld"}, 220)),
    rpeSpin_(GarminUiHelper::makeSpinBox(1, 10, 5, " / 10", 120)),
    feelingCombo_(GarminUiHelper::makeComboBox(
        {"Licht & fris", "Goed / stabiel", "Vermoeid", "Zwaar"}, 165)),
    notesEdit_(new QTextEdit),
    saveEntryBtn_(GarminUiHelper::makePrimaryButton("Dagboekregel opslaan")),
    deleteEntryBtn_(GarminUiHelper::makeSecondaryButton("Verwijder selectie")),
    journalList_(GarminUiHelper::makeListWidget(165)),
    detailViewLbl_(new QLabel("Selecteer een dagboekregel om de notities per onderdeel te bekijken.")),
    statusLbl_(new QLabel) {
    notesEdit_->setPlaceholderText("Notities per onderdeel (bijv. ademhaling, hartslag, ondergrond of aanpassingen)...");
    notesEdit_->setMaximumHeight(85);
    detailViewLbl_->setWordWrap(true);
    detailViewLbl_->setProperty("mutedText", true);
    routeMatchSummaryLbl_->setWordWrap(true);
    routeMatchSummaryLbl_->setProperty("mutedText", true);
    routeProfileLbl_->setWordWrap(true);
    routeProfileLbl_->setProperty("mutedText", true);

    const QString primaryBtnStyle =
        "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #0066a1; border-color: #0066a1; color: #ffffff; }";
    matchRoutesBtn_->setStyleSheet(primaryBtnStyle);
    saveEntryBtn_->setStyleSheet(primaryBtnStyle);

    auto* matchGrid = new QGridLayout;
    matchGrid->setHorizontalSpacing(10);
    matchGrid->setVerticalSpacing(10);
    matchGrid->addWidget(GarminUiHelper::makeSectionLabel("Doelafstand:"), 0, 0);
    matchGrid->addWidget(targetDistSpin_, 0, 1);
    matchGrid->addWidget(GarminUiHelper::makeSectionLabel("Marge (+/-):"), 0, 2);
    matchGrid->addWidget(marginKmSpin_, 0, 3);
    matchGrid->addWidget(GarminUiHelper::makeSectionLabel("Max. stijging:"), 1, 0);
    matchGrid->addWidget(maxElevSpin_, 1, 1);
    matchGrid->addWidget(GarminUiHelper::makeSectionLabel("Type route:"), 1, 2);
    matchGrid->addWidget(routeTypeFilterCombo_, 1, 3);

    auto* matchBtnRow = new QHBoxLayout;
    matchBtnRow->setSpacing(8);
    matchBtnRow->addWidget(matchRoutesBtn_);
    matchBtnRow->addWidget(reloadRoutesBtn_);
    matchBtnRow->addWidget(attachGpxBtn_);
    matchBtnRow->addStretch();

    auto* routeCardLay = new QVBoxLayout;
    routeCardLay->setSpacing(10);
    routeCardLay->addLayout(matchGrid);
    routeCardLay->addLayout(matchBtnRow);
    routeCardLay->addWidget(routeMatchSummaryLbl_);
    routeCardLay->addWidget(matchedRoutesList_);
    routeCardLay->addWidget(routeMapWidget_);
    routeCardLay->addWidget(routeProfileLbl_);
    QFrame* routeCard = GarminUiHelper::makeCard("Route-matching & parcours (GPX & sync)", routeCardLay);

    auto* journalGrid = new QGridLayout;
    journalGrid->setHorizontalSpacing(10);
    journalGrid->setVerticalSpacing(10);
    journalGrid->addWidget(GarminUiHelper::makeSectionLabel("Sessie:"), 0, 0);
    journalGrid->addWidget(sessionTitleEdit_, 0, 1);
    journalGrid->addWidget(GarminUiHelper::makeSectionLabel("Onderdeel:"), 0, 2);
    journalGrid->addWidget(componentCombo_, 0, 3);
    journalGrid->addWidget(GarminUiHelper::makeSectionLabel("Gevoel:"), 1, 0);
    journalGrid->addWidget(feelingCombo_, 1, 1);
    journalGrid->addWidget(GarminUiHelper::makeSectionLabel("Zwaarte (RPE):"), 1, 2);
    journalGrid->addWidget(rpeSpin_, 1, 3);
    journalGrid->addWidget(GarminUiHelper::makeSectionLabel("Gekoppelde route:"), 2, 0);
    journalGrid->addWidget(routeLinkCombo_, 2, 1, 1, 3);

    auto* journalBtnRow = new QHBoxLayout;
    journalBtnRow->setSpacing(8);
    journalBtnRow->addWidget(saveEntryBtn_);
    journalBtnRow->addWidget(deleteEntryBtn_);
    journalBtnRow->addStretch();

    auto* journalInputLay = new QVBoxLayout;
    journalInputLay->setSpacing(10);
    journalInputLay->addLayout(journalGrid);
    journalInputLay->addWidget(notesEdit_);
    journalInputLay->addLayout(journalBtnRow);
    QFrame* journalInputCard = GarminUiHelper::makeCard("Trainingsdagboek — nieuwe regel", journalInputLay);

    auto* journalListLay = new QVBoxLayout;
    journalListLay->setSpacing(10);
    journalListLay->addWidget(journalList_);
    journalListLay->addWidget(detailViewLbl_);
    QFrame* journalListCard = GarminUiHelper::makeCard("Opgeslagen dagboekregels", journalListLay);

    auto* mainLay = new QVBoxLayout;
    mainLay->setContentsMargins(20, 20, 20, 24);
    mainLay->setSpacing(16);
    mainLay->addWidget(routeCard);
    mainLay->addWidget(journalInputCard);
    mainLay->addWidget(journalListCard);
    mainLay->addWidget(statusLbl_);
    mainLay->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLay);

    connect(reloadRoutesBtn_, &QPushButton::clicked, this, &RoutesJournalTab::onReloadRoutes);
    connect(matchRoutesBtn_, &QPushButton::clicked, this, &RoutesJournalTab::onMatchRoutes);
    connect(attachGpxBtn_, &QPushButton::clicked, this, &RoutesJournalTab::onAttachGpxToSelectedRoute);
    connect(matchedRoutesList_, &QListWidget::currentRowChanged,
            this, &RoutesJournalTab::onMatchedRouteSelected);
    connect(saveEntryBtn_, &QPushButton::clicked, this, &RoutesJournalTab::onSaveJournalEntry);
    connect(deleteEntryBtn_, &QPushButton::clicked, this, &RoutesJournalTab::onDeleteSelectedEntry);
    connect(journalList_, &QListWidget::itemSelectionChanged, this, &RoutesJournalTab::onJournalSelectionChanged);

    routes_ = HardwareSyncStorage::loadRoutes(HardwareSyncStorage::routesFilePath());
    journalEntries_ = loadJournal();

    refreshRouteCombo();
    refreshJournalList();
    onMatchRoutes();
    GarminUiHelper::setStatus(statusLbl_, "Routes & Dagboek gereed.");
}

QString RoutesJournalTab::journalFilePath() {
    return QDir(HardwareSyncStorage::projectDataDir()).filePath("training_journal.txt");
}

std::vector<JournalEntry> RoutesJournalTab::loadJournal() const {
    std::vector<JournalEntry> items;
    QFile file(journalFilePath());
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return items;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const QStringList cols = line.split('|');
        if (cols.size() < 6) {
            continue;
        }

        JournalEntry e;
        e.dateStr = cols[0];
        e.sessionTitle = cols[1];
        e.componentType = cols[2];
        e.matchedRoute = cols[3];
        e.rpe = std::clamp(cols[4].toInt(), 1, 10);
        e.feeling = cols[5];
        e.notes = (cols.size() >= 7) ? cols[6] : QString();
        items.push_back(std::move(e));
    }
    return items;
}

void RoutesJournalTab::saveJournal(const std::vector<JournalEntry>& entries) const {
    const QString path = journalFilePath();
    QFileInfo info(path);
    QDir().mkpath(info.absolutePath());

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "# dateStr|sessionTitle|componentType|matchedRoute|rpe|feeling|notes\n";
    for (const auto& e : entries) {
        out << sanitizeJournalField(e.dateStr) << '|'
            << sanitizeJournalField(e.sessionTitle) << '|'
            << sanitizeJournalField(e.componentType) << '|'
            << sanitizeJournalField(e.matchedRoute) << '|'
            << e.rpe << '|'
            << sanitizeJournalField(e.feeling) << '|'
            << sanitizeJournalField(e.notes) << '\n';
    }
}

void RoutesJournalTab::refreshRouteCombo() {
    const QString prev = routeLinkCombo_->currentText();
    routeLinkCombo_->clear();
    routeLinkCombo_->addItem(QStringLiteral("Geen route gekoppeld"));
    for (const auto& r : routes_) {
        routeLinkCombo_->addItem(QString("%1 (%2 km)").arg(r.name).arg(r.distanceKm, 0, 'f', 1));
    }
    const int idx = routeLinkCombo_->findText(prev);
    if (idx >= 0) {
        routeLinkCombo_->setCurrentIndex(idx);
    }
}

void RoutesJournalTab::onReloadRoutes() {
    routes_ = HardwareSyncStorage::loadRoutes(HardwareSyncStorage::routesFilePath());
    refreshRouteCombo();
    onMatchRoutes();
    GarminUiHelper::setStatus(
        statusLbl_,
        QString("Routes herladen uit data/synced_routes.txt (%1 gevonden).").arg(routes_.size()));
}

void RoutesJournalTab::onMatchRoutes() {
    matchedRoutesList_->clear();

    if (routes_.empty()) {
        routeMatchSummaryLbl_->setText(
            "Nog geen routes beschikbaar in data/synced_routes.txt. Importeer een GPX-bestand in Hardware & Sync "
            "om routes te testen; het trainingsdagboek werkt intussen ook zonder route.");
        routeProfileLbl_->setText("Geen route geselecteerd.");
        routeMapWidget_->clearRoute();
        return;
    }

    const double targetKm = targetDistSpin_->value();
    const double marginKm = marginKmSpin_->value();
    const int maxElevM = maxElevSpin_->value();
    const QString wantedType = routeTypeFilterCombo_->currentText();

    int matchCount = 0;
    for (int i = 0; i < static_cast<int>(routes_.size()); ++i) {
        const auto& r = routes_[i];
        const double diffKm = std::abs(r.distanceKm - targetKm);
        const bool distOk = diffKm <= marginKm;
        const bool elevOk = (maxElevM == 0) || (r.elevationGainM <= static_cast<double>(maxElevM));
        const bool typeOk = (wantedType == QStringLiteral("Alle types")) ||
                            (r.routeType.compare(wantedType, Qt::CaseInsensitive) == 0);

        if (distOk && elevOk && typeOk) {
            ++matchCount;
            const QString line = QString("Match (%1 km verschil) • %2")
                                     .arg(diffKm, 0, 'f', 1)
                                     .arg(r.summaryLine());
            auto* item = new QListWidgetItem(line, matchedRoutesList_);
            item->setData(Qt::UserRole, i);
        }
    }

    routeMatchSummaryLbl_->setText(
        QString("%1 van de %2 route(s) passen binnen %3 ± %4 km, max. %5 m stijging (%6).")
            .arg(matchCount)
            .arg(routes_.size())
            .arg(targetKm, 0, 'f', 1)
            .arg(marginKm, 0, 'f', 1)
            .arg(maxElevM)
            .arg(wantedType));

    if (matchedRoutesList_->count() > 0) {
        matchedRoutesList_->setCurrentRow(0);
    } else {
        routeProfileLbl_->setText("Geen matchende route geselecteerd.");
        routeMapWidget_->clearRoute();
    }
}

void RoutesJournalTab::onMatchedRouteSelected(int row) {
    QListWidgetItem* item = matchedRoutesList_->item(row);
    if (!item) {
        routeProfileLbl_->setText("Klik op een gematchte route om het verloop en profiel te bekijken.");
        routeMapWidget_->clearRoute();
        return;
    }

    const int routeIdx = item->data(Qt::UserRole).toInt();
    if (routeIdx < 0 || routeIdx >= static_cast<int>(routes_.size())) {
        return;
    }

    const SyncedRoute& r = routes_[routeIdx];

    const QString comboLabel = QString("%1 (%2 km)").arg(r.name).arg(r.distanceKm, 0, 'f', 1);
    const int comboIdx = routeLinkCombo_->findText(comboLabel);
    if (comboIdx >= 0) {
        routeLinkCombo_->setCurrentIndex(comboIdx);
    }

    routeMapWidget_->setRouteData(r.name, r.distanceKm, r.elevationGainM, r.routeType, r.gpxPath);

    const double avgGradePct = (r.distanceKm > 0.05)
                                   ? (r.elevationGainM / (r.distanceKm * 1000.0)) * 100.0
                                   : 0.0;
    const int estMinutes = static_cast<int>(std::lround(r.distanceKm * 5.25));
    const int estH = estMinutes / 60;
    const int estM = estMinutes % 60;
    const QString estTimeStr = (estH > 0)
                                   ? QString("%1u %2m").arg(estH).arg(estM, 2, 10, QLatin1Char('0'))
                                   : QString("%1 min").arg(estMinutes);

    const QString climbNote = (r.elevationGainM >= 150.0)
                                  ? QString("Heuvelachtig/klimmend verloop (+%1 m, gem. %2%)")
                                        .arg(static_cast<int>(std::lround(r.elevationGainM)))
                                        .arg(avgGradePct, 0, 'f', 1)
                                  : QString("Vlak tot licht glooiend verloop (+%1 m, gem. %2%)")
                                        .arg(static_cast<int>(std::lround(r.elevationGainM)))
                                        .arg(avgGradePct, 0, 'f', 1);

    routeProfileLbl_->setText(
        QString("Route: %1 (%2) • Afstand: %3 km • Geschatte duur (~5:15/km): %4\n"
                "Verloop: %5 → Start (0 km) → Opbouw/kern (~%6 km) → Finish (%7 km)")
            .arg(r.name, r.routeType)
            .arg(r.distanceKm, 0, 'f', 1)
            .arg(estTimeStr, climbNote)
            .arg(r.distanceKm * 0.5, 0, 'f', 1)
            .arg(r.distanceKm, 0, 'f', 1));
}

void RoutesJournalTab::onAttachGpxToSelectedRoute() {
    QListWidgetItem* item = matchedRoutesList_->currentItem();
    if (!item) {
        GarminUiHelper::setStatus(statusLbl_, "Selecteer eerst een route om een GPX-bestand aan te koppelen.", true);
        return;
    }

    const int routeIdx = item->data(Qt::UserRole).toInt();
    if (routeIdx < 0 || routeIdx >= static_cast<int>(routes_.size())) {
        return;
    }

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        "Kies GPX-bestand voor deze route",
        QString(),
        "GPX-bestanden (*.gpx);;Alle bestanden (*.*)");

    if (filePath.isEmpty()) {
        return;
    }

    routes_[routeIdx].gpxPath = filePath;
    HardwareSyncStorage::saveRoutes(HardwareSyncStorage::routesFilePath(), routes_);
    onMatchRoutes();
    GarminUiHelper::setStatus(statusLbl_, "GPX-bestand gekoppeld; het echte GPS-parcours wordt nu getekend.");
}

void RoutesJournalTab::onSaveJournalEntry() {
    QString title = sessionTitleEdit_->text().trimmed();
    if (title.isEmpty()) {
        title = QString("%1 sessie").arg(componentCombo_->currentText());
    }

    JournalEntry entry;
    entry.dateStr = QDate::currentDate().toString("yyyy-MM-dd");
    entry.sessionTitle = title;
    entry.componentType = componentCombo_->currentText();
    entry.matchedRoute = routeLinkCombo_->currentText();
    entry.rpe = rpeSpin_->value();
    entry.feeling = feelingCombo_->currentText();
    entry.notes = notesEdit_->toPlainText().trimmed();

    journalEntries_.insert(journalEntries_.begin(), entry);
    saveJournal(journalEntries_);
    refreshJournalList();

    sessionTitleEdit_->clear();
    notesEdit_->clear();
    GarminUiHelper::setStatus(statusLbl_, "Dagboekregel opgeslagen in data/training_journal.txt.");
}

void RoutesJournalTab::onDeleteSelectedEntry() {
    const int row = journalList_->currentRow();
    if (row < 0 || row >= static_cast<int>(journalEntries_.size())) {
        GarminUiHelper::setStatus(statusLbl_, "Selecteer eerst een dagboekregel om te verwijderen.", true);
        return;
    }

    journalEntries_.erase(journalEntries_.begin() + row);
    saveJournal(journalEntries_);
    refreshJournalList();
    GarminUiHelper::setStatus(statusLbl_, "Geselecteerde dagboekregel verwijderd.");
}

void RoutesJournalTab::onJournalSelectionChanged() {
    const int row = journalList_->currentRow();
    if (row < 0 || row >= static_cast<int>(journalEntries_.size())) {
        detailViewLbl_->setText("Selecteer een dagboekregel om de notities per onderdeel te bekijken.");
        return;
    }

    const JournalEntry& e = journalEntries_[row];
    const QString noteText = e.notes.isEmpty() ? QStringLiteral("(Geen notities ingevuld)") : e.notes;
    detailViewLbl_->setText(
        QString("Datum: %1 | Sessie: %2 | Onderdeel: %3 | Gevoel: %4 | RPE: %5/10 | Route: %6\nNotitie: %7")
            .arg(e.dateStr, e.sessionTitle, e.componentType, e.feeling)
            .arg(e.rpe)
            .arg(e.matchedRoute, noteText));
}

void RoutesJournalTab::refreshJournalList() {
    journalList_->clear();
    for (const auto& e : journalEntries_) {
        journalList_->addItem(e.summaryLine());
    }
    if (journalEntries_.empty()) {
        detailViewLbl_->setText("Nog geen dagboekregels opgeslagen.");
    }
}

} // namespace endurancehub