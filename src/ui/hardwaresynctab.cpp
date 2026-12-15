#include "ui/hardwaresynctab.h"

#include "engines/PsocLink.h"
#include "models/DataLocation.h"
#include "ui/psocpanel.h"

#include <QCheckBox>
#include <QDate>
#include <QDateTime>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>
#include <QXmlStreamReader>
#include <algorithm>
#include <cmath>

#include "ui/garminUiHelper.h"

namespace endurancehub {

namespace {

constexpr double kEarthRadiusMeters = 6371000.0;

double degToRad(double deg) {
    return deg * (3.14159265358979323846 / 180.0);
}

double haversineMeters(double lat1, double lon1, double lat2, double lon2) {
    const double dLat = degToRad(lat2 - lat1);
    const double dLon = degToRad(lon2 - lon1);
    const double a = std::sin(dLat / 2.0) * std::sin(dLat / 2.0) +
                     std::cos(degToRad(lat1)) * std::cos(degToRad(lat2)) *
                         std::sin(dLon / 2.0) * std::sin(dLon / 2.0);
    const double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(std::max(0.0, 1.0 - a)));
    return kEarthRadiusMeters * c;
}

QString mapRouteType(const QString& sportType) {
    const QString lower = sportType.toLower();
    if (lower.contains("trail")) return QStringLiteral("Trail");
    if (lower.contains("ride") || lower.contains("bike") || lower.contains("cycling")) return QStringLiteral("Fiets");
    if (lower.contains("walk") || lower.contains("hike")) return QStringLiteral("Wandeling");
    return QStringLiteral("Weg / Duur");
}

// Vereiste 60: a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above)
// Echte koppeling met het Intervals.icu-account van de gebruiker: een HTTP-GET naar de REST-API met Basic
// authenticatie (API-sleutel uit data/intervals_config.txt) haalt activiteiten (/activities) en slaap/HRV-
// gegevens (/wellness) op; de routes worden uit de activiteiten afgeleid. De aanvraag loopt met een eigen
// QEventLoop in de werkthread, zodat de UI vlot blijft, en bij een gezette annuleer-vlag wordt ze
// afgebroken. Zo bevat de app echte trainingsgegevens in plaats van enkel handmatige invoer.
QByteArray fetchIntervalsJsonSync(const QUrl& url, const QString& apiKey, std::atomic<bool>& cancelFlag) {
    QNetworkAccessManager nam;
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "EnduranceHub-Qt6/1.0");
    req.setRawHeader("Accept", "application/json");

    const QByteArray credentials = QByteArray("API_KEY:") + apiKey.toUtf8();
    req.setRawHeader("Authorization", QByteArray("Basic ") + credentials.toBase64());

    QEventLoop loop;
    QNetworkReply* reply = nam.get(req);

    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    if (cancelFlag.load()) {
        reply->abort();
    }
    loop.exec();

    QByteArray out;
    if (reply->error() == QNetworkReply::NoError) {
        out = reply->readAll();
    } else {
        out = QByteArray("ERROR:") + reply->errorString().toUtf8();
    }
    reply->deleteLater();
    return out;
}

bool parseGpxFile(const QString& filePath, bool autoSyncRoutes,
                  SyncedActivity& outActivity, SyncedRoute& outRoute,
                  bool& outHasRoute, QString& outError) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        outError = "Kan bestand niet openen.";
        return false;
    }

    QXmlStreamReader xml(&file);
    QString trackName;
    QString firstTimeStr;
    QString lastTimeStr;
    QString currentTimeStr;

    bool inTrk = false;
    bool inTrkpt = false;
    bool hasCurLatLon = false;
    double curLat = 0.0;
    double curLon = 0.0;
    bool hasCurEle = false;
    double curEle = 0.0;

    bool hasPrevPt = false;
    double prevLat = 0.0;
    double prevLon = 0.0;
    bool hasPrevEle = false;
    double prevEle = 0.0;

    double totalDistanceM = 0.0;
    double totalGainM = 0.0;
    int pointCount = 0;

    while (!xml.atEnd() && !xml.hasError()) {
        const QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            const QString name = xml.name().toString();
            if (name == "trk") {
                inTrk = true;
            } else if (name == "name" && inTrk && !inTrkpt && trackName.isEmpty()) {
                trackName = xml.readElementText().trimmed();
            } else if (name == "trkpt") {
                inTrkpt = true;
                hasCurLatLon = false;
                hasCurEle = false;
                currentTimeStr.clear();

                const QString latStr = xml.attributes().value("lat").toString();
                const QString lonStr = xml.attributes().value("lon").toString();
                bool okLat = false;
                bool okLon = false;
                const double latVal = latStr.toDouble(&okLat);
                const double lonVal = lonStr.toDouble(&okLon);
                if (okLat && okLon) {
                    curLat = latVal;
                    curLon = lonVal;
                    hasCurLatLon = true;
                }
            } else if (name == "ele" && inTrkpt) {
                bool okEle = false;
                const double eleVal = xml.readElementText().trimmed().toDouble(&okEle);
                if (okEle) {
                    curEle = eleVal;
                    hasCurEle = true;
                }
            } else if (name == "time" && inTrkpt) {
                currentTimeStr = xml.readElementText().trimmed();
            }
        } else if (token == QXmlStreamReader::EndElement) {
            const QString name = xml.name().toString();
            if (name == "trkpt") {
                if (hasCurLatLon) {
                    ++pointCount;
                    if (!currentTimeStr.isEmpty()) {
                        if (firstTimeStr.isEmpty()) {
                            firstTimeStr = currentTimeStr;
                        }
                        lastTimeStr = currentTimeStr;
                    }
                    if (hasPrevPt) {
                        totalDistanceM += haversineMeters(prevLat, prevLon, curLat, curLon);
                    }
                    if (hasCurEle && hasPrevEle) {
                        const double diff = curEle - prevEle;
                        if (diff > 0.5) {
                            totalGainM += diff;
                        }
                    }
                    prevLat = curLat;
                    prevLon = curLon;
                    hasPrevPt = true;
                    if (hasCurEle) {
                        prevEle = curEle;
                        hasPrevEle = true;
                    }
                }
                inTrkpt = false;
            } else if (name == "trk") {
                inTrk = false;
            }
        }
    }

    if (xml.hasError()) {
        outError = "Ongeldige XML/GPX: " + xml.errorString();
        return false;
    }

    if (pointCount == 0) {
        outError = "Geen trackpunten (<trkpt>) gevonden in GPX.";
        return false;
    }

    const QFileInfo info(filePath);
    outActivity.id = info.fileName();
    outActivity.title = trackName.isEmpty() ? info.baseName() : trackName;
    outActivity.sportType = "GPX";
    outActivity.distanceKm = totalDistanceM / 1000.0;
    outActivity.elevationGainM = totalGainM;
    outActivity.avgHrBpm = 0;
    outActivity.gpxPath = filePath;

    QDateTime t0 = QDateTime::fromString(firstTimeStr, Qt::ISODate);
    if (!t0.isValid()) {
        t0 = QDateTime::fromString(firstTimeStr, Qt::ISODateWithMs);
    }
    QDateTime t1 = QDateTime::fromString(lastTimeStr, Qt::ISODate);
    if (!t1.isValid()) {
        t1 = QDateTime::fromString(lastTimeStr, Qt::ISODateWithMs);
    }

    outActivity.dateStr = t0.isValid()
                              ? t0.date().toString("yyyy-MM-dd")
                              : info.lastModified().date().toString("yyyy-MM-dd");
    outActivity.movingTimeSec = (t0.isValid() && t1.isValid() && t1 >= t0)
                                    ? static_cast<int>(t0.secsTo(t1))
                                    : 0;

    outHasRoute = autoSyncRoutes && outActivity.distanceKm >= 0.2;
    if (outHasRoute) {
        outRoute.name = outActivity.title;
        outRoute.distanceKm = outActivity.distanceKm;
        outRoute.elevationGainM = outActivity.elevationGainM;
        outRoute.routeType = outActivity.elevationGainM >= 150.0 ? "Trail / Klim" : "Weg / Duur";
        outRoute.source = "GPX-bestand";
        outRoute.gpxPath = filePath;
    }

    return true;
}

} // namespace

HardwareSyncTab::HardwareSyncTab(QWidget* parent)
    : QWidget(parent),
    athleteIdEdit_(GarminUiHelper::makeLineEdit("Athlete ID (bijv. 0 of i12345)", 160)),
    apiKeyEdit_(GarminUiHelper::makeLineEdit("Intervals.icu API Key", 230)),
    daysBackSpin_(GarminUiHelper::makeSpinBox(1, 90, 14, " dagen", 110)),
    autoRoutesCheck_(new QCheckBox("Routes automatisch opslaan voor Routes & Dagboek")),
    sleepWellnessCheck_(new QCheckBox("Slaap, HRV & rusthartslag ophalen (wellness)")),
    saveCfgBtn_(GarminUiHelper::makeSecondaryButton("Sleutel opslaan")),
    syncIntervalsBtn_(GarminUiHelper::makePrimaryButton("Synchroniseer Intervals.icu")),
    importGpxBtn_(GarminUiHelper::makeSecondaryButton("Importeer GPX")),
    cancelBtn_(GarminUiHelper::makeSecondaryButton("Annuleren")),
    clearBtn_(GarminUiHelper::makeSecondaryButton("Lijsten wissen")),
    progressBar_(new QProgressBar),
    stepLabel_(new QLabel("Klaar om te synchroniseren of GPX te importeren")),
    activityCountLbl_(new QLabel("0")),
    routeCountLbl_(new QLabel("0")),
    lastSyncLbl_(new QLabel("Nog niets gesynchroniseerd")),
    activityList_(GarminUiHelper::makeListWidget(165)),
    routeList_(GarminUiHelper::makeListWidget(165)),
    wellnessList_(GarminUiHelper::makeListWidget(150)),
    statusLbl_(new QLabel),
    psocPanel_(new PsocPanel) {
    apiKeyEdit_->setEchoMode(QLineEdit::Password);
    autoRoutesCheck_->setChecked(true);
    sleepWellnessCheck_->setChecked(true);
    cancelBtn_->setEnabled(false);

    activityCountLbl_->setProperty("metricAccent", true);
    routeCountLbl_->setProperty("metricValue", true);
    lastSyncLbl_->setStyleSheet("font-size: 14px; font-weight: 600; color: #0f172a;");
    stepLabel_->setProperty("mutedText", true);

    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(true);
    progressBar_->setMinimumHeight(18);
    progressBar_->setStyleSheet(
        "QProgressBar { background-color: #e2e8f0; border: none; border-radius: 6px; "
        "text-align: center; font-size: 11px; font-weight: 600; color: #0f172a; }"
        "QProgressBar::chunk { background-color: #007cc3; border-radius: 6px; }");

    auto* kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(28);

    auto* actBox = new QVBoxLayout;
    actBox->setSpacing(2);
    auto* actSub = new QLabel("Activiteiten");
    actSub->setProperty("mutedText", true);
    actBox->addWidget(actSub);
    actBox->addWidget(activityCountLbl_);

    auto* rtBox = new QVBoxLayout;
    rtBox->setSpacing(2);
    auto* rtSub = new QLabel("Beschikbare routes");
    rtSub->setProperty("mutedText", true);
    rtBox->addWidget(rtSub);
    rtBox->addWidget(routeCountLbl_);

    auto* lastBox = new QVBoxLayout;
    lastBox->setSpacing(2);
    auto* lastSub = new QLabel("Laatste update");
    lastSub->setProperty("mutedText", true);
    lastBox->addWidget(lastSub);
    lastBox->addWidget(lastSyncLbl_);

    kpiRow->addLayout(actBox);
    kpiRow->addLayout(rtBox);
    kpiRow->addLayout(lastBox);
    kpiRow->addStretch();

    auto* cfgGrid = new QGridLayout;
    cfgGrid->setHorizontalSpacing(10);
    cfgGrid->setVerticalSpacing(10);
    cfgGrid->addWidget(GarminUiHelper::makeSectionLabel("Athlete ID:"), 0, 0);
    cfgGrid->addWidget(athleteIdEdit_, 0, 1);
    cfgGrid->addWidget(GarminUiHelper::makeSectionLabel("API Key:"), 0, 2);
    cfgGrid->addWidget(apiKeyEdit_, 0, 3);
    cfgGrid->addWidget(GarminUiHelper::makeSectionLabel("Periode:"), 1, 0);
    cfgGrid->addWidget(daysBackSpin_, 1, 1);
    cfgGrid->addWidget(sleepWellnessCheck_, 1, 2);
    cfgGrid->addWidget(autoRoutesCheck_, 1, 3);

    auto* actionRow = new QHBoxLayout;
    actionRow->setSpacing(8);
    actionRow->addWidget(syncIntervalsBtn_);
    actionRow->addWidget(importGpxBtn_);
    actionRow->addWidget(cancelBtn_);
    actionRow->addWidget(saveCfgBtn_);
    actionRow->addWidget(clearBtn_);
    actionRow->addStretch();

    auto* syncLayout = new QVBoxLayout;
    syncLayout->setSpacing(12);
    syncLayout->addLayout(kpiRow);
    syncLayout->addLayout(cfgGrid);
    syncLayout->addLayout(actionRow);
    syncLayout->addWidget(stepLabel_);
    syncLayout->addWidget(progressBar_);
    QFrame* syncCard = GarminUiHelper::makeCard("Intervals.icu (horloge / Strava) & GPX-import", syncLayout);

    auto* actCardLayout = new QVBoxLayout;
    actCardLayout->setSpacing(10);
    actCardLayout->addWidget(activityList_);
    QFrame* actCard = GarminUiHelper::makeCard("Activiteiten", actCardLayout);

    auto* rtCardLayout = new QVBoxLayout;
    rtCardLayout->setSpacing(10);
    rtCardLayout->addWidget(routeList_);
    QFrame* rtCard = GarminUiHelper::makeCard("Routes (voor Routes & Dagboek)", rtCardLayout);

    auto* listsRow = new QHBoxLayout;
    listsRow->setSpacing(18);
    listsRow->addWidget(actCard, 1);
    listsRow->addWidget(rtCard, 1);

    auto* wellCardLayout = new QVBoxLayout;
    wellCardLayout->setSpacing(10);
    wellCardLayout->addWidget(wellnessList_);
    QFrame* wellCard = GarminUiHelper::makeCard("Slaap, HRV & herstel (Intervals.icu wellness)", wellCardLayout);

    auto* mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);
    mainLayout->addWidget(psocPanel_);
    mainLayout->addWidget(syncCard);
    mainLayout->addLayout(listsRow);
    mainLayout->addWidget(wellCard);
    mainLayout->addWidget(statusLbl_);
    mainLayout->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLayout);

    const QString primaryBtnStyle =
        "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #0066a1; border-color: #0066a1; color: #ffffff; }"
        "QPushButton:disabled { background-color: #93c5fd; border-color: #93c5fd; color: #ffffff; }";
    syncIntervalsBtn_->setStyleSheet(primaryBtnStyle);

    connect(saveCfgBtn_, &QPushButton::clicked, this, &HardwareSyncTab::onSaveIntervalsConfig);
    connect(syncIntervalsBtn_, &QPushButton::clicked, this, &HardwareSyncTab::onSyncIntervals);
    connect(importGpxBtn_, &QPushButton::clicked, this, &HardwareSyncTab::onImportGpxFiles);
    connect(cancelBtn_, &QPushButton::clicked, this, &HardwareSyncTab::onCancelWork);
    connect(clearBtn_, &QPushButton::clicked, this, &HardwareSyncTab::onClearSyncedData);

    intervalsCfg_ = HardwareSyncStorage::loadIntervalsConfig(HardwareSyncStorage::intervalsConfigFilePath());
    activities_ = HardwareSyncStorage::loadActivities(HardwareSyncStorage::activitiesFilePath());
    routes_ = HardwareSyncStorage::loadRoutes(HardwareSyncStorage::routesFilePath());
    wellness_ = HardwareSyncStorage::loadWellness(HardwareSyncStorage::wellnessFilePath());

    athleteIdEdit_->setText(intervalsCfg_.athleteId.isEmpty() ? QStringLiteral("0") : intervalsCfg_.athleteId);
    apiKeyEdit_->setText(intervalsCfg_.apiKey);
    daysBackSpin_->setValue(intervalsCfg_.daysBack);
    autoRoutesCheck_->setChecked(intervalsCfg_.autoSyncRoutes);
    sleepWellnessCheck_->setChecked(intervalsCfg_.syncSleepWellness);

    refreshLists();
    GarminUiHelper::setStatus(statusLbl_, "Klaar. Gegevens staan in " + HardwareSyncStorage::projectDataDir());
}

PsocLink* HardwareSyncTab::psocLink() const { return psocPanel_->link(); }

// Vereiste 24: at least 2 destructors
// De synchronisatie draait in een eigen thread (workerThread_). De destructor vraagt die te stoppen
// (cancelRequested_) en wacht met join() tot ze klaar is. Zonder join() zou std::terminate() de app
// laten crashen, omdat een std::thread die nog loopt niet vernietigd mag worden.
HardwareSyncTab::~HardwareSyncTab() {
    cancelRequested_.store(true);
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
}

void HardwareSyncTab::onSaveIntervalsConfig() {
    intervalsCfg_.athleteId = athleteIdEdit_->text().trimmed().isEmpty()
    ? QStringLiteral("0")
    : athleteIdEdit_->text().trimmed();
    intervalsCfg_.apiKey = apiKeyEdit_->text().trimmed();
    intervalsCfg_.daysBack = daysBackSpin_->value();
    intervalsCfg_.autoSyncRoutes = autoRoutesCheck_->isChecked();
    intervalsCfg_.syncSleepWellness = sleepWellnessCheck_->isChecked();

    HardwareSyncStorage::saveIntervalsConfig(HardwareSyncStorage::intervalsConfigFilePath(), intervalsCfg_);
    GarminUiHelper::setStatus(statusLbl_, "Intervals.icu-instellingen opgeslagen in data/intervals_config.txt.");
}

void HardwareSyncTab::onSyncIntervals() {
    if (taskRunning_.load()) {
        return;
    }

    IntervalsConfig cfg;
    cfg.athleteId = athleteIdEdit_->text().trimmed().isEmpty()
                        ? QStringLiteral("0")
                        : athleteIdEdit_->text().trimmed();
    cfg.apiKey = apiKeyEdit_->text().trimmed();
    cfg.daysBack = daysBackSpin_->value();
    cfg.autoSyncRoutes = autoRoutesCheck_->isChecked();
    cfg.syncSleepWellness = sleepWellnessCheck_->isChecked();

    if (cfg.apiKey.isEmpty()) {
        GarminUiHelper::setStatus(
            statusLbl_,
            "Vul eerst je Intervals.icu API Key in (Settings -> Developer Settings).",
            true);
        return;
    }

    intervalsCfg_ = cfg;
    HardwareSyncStorage::saveIntervalsConfig(HardwareSyncStorage::intervalsConfigFilePath(), intervalsCfg_);

    if (workerThread_.joinable()) {
        workerThread_.join();
    }

    cancelRequested_.store(false);
    taskRunning_.store(true);
    syncIntervalsBtn_->setEnabled(false);
    importGpxBtn_->setEnabled(false);
    cancelBtn_->setEnabled(true);
    setProgressState(15, "Activiteiten ophalen van Intervals.icu...");

    // Vereiste 50: useful usage of threads
    // Het ophalen bij Intervals.icu kan seconden duren. Dat gebeurt op een aparte std::thread, zodat het
    // venster blijft reageren en je kan annuleren (via std::atomic cancelRequested_). Het resultaat gaat
    // met QMetaObject::invokeMethod terug naar de UI-thread, want alleen die mag widgets aanpassen.
    workerThread_ = std::thread(&HardwareSyncTab::runIntervalsWorker, this, cfg);
}

void HardwareSyncTab::onImportGpxFiles() {
    if (taskRunning_.load()) {
        return;
    }

    const QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Kies GPX-bestanden",
        QString(),
        "GPX-bestanden (*.gpx);;Alle bestanden (*.*)");

    if (files.isEmpty()) {
        return;
    }

    if (workerThread_.joinable()) {
        workerThread_.join();
    }

    cancelRequested_.store(false);
    taskRunning_.store(true);
    syncIntervalsBtn_->setEnabled(false);
    importGpxBtn_->setEnabled(false);
    cancelBtn_->setEnabled(true);
    setProgressState(5, "GPX-bestanden verwerken op achtergrondthread...");

    workerThread_ = std::thread(
        &HardwareSyncTab::runGpxImportWorker,
        this,
        files,
        autoRoutesCheck_->isChecked());
}

void HardwareSyncTab::onCancelWork() {
    if (!taskRunning_.load()) {
        return;
    }
    cancelRequested_.store(true);
    cancelBtn_->setEnabled(false);
    setProgressState(progressBar_->value(), "Actie wordt afgebroken...");
}

void HardwareSyncTab::onClearSyncedData() {
    if (taskRunning_.load()) {
        return;
    }
    activities_.clear();
    routes_.clear();
    wellness_.clear();
    HardwareSyncStorage::saveActivities(HardwareSyncStorage::activitiesFilePath(), activities_);
    HardwareSyncStorage::saveRoutes(HardwareSyncStorage::routesFilePath(), routes_);
    HardwareSyncStorage::saveWellness(HardwareSyncStorage::wellnessFilePath(), wellness_);
    refreshLists();
    progressBar_->setValue(0);
    stepLabel_->setText("Klaar om te synchroniseren of GPX te importeren");
    lastSyncLbl_->setText("Nog niets gesynchroniseerd");
    GarminUiHelper::setStatus(statusLbl_, "Activiteiten, routes en slaap-/HRV-lijst gewist.");
}

void HardwareSyncTab::runIntervalsWorker(IntervalsConfig cfg) {
    SyncRunResult result;

    const QDate oldestDate = QDate::currentDate().addDays(-cfg.daysBack);
    const QString oldestStr = oldestDate.toString("yyyy-MM-dd");

    QUrl actUrl(QString("https://intervals.icu/api/v1/athlete/%1/activities").arg(cfg.athleteId));
    QUrlQuery actQuery;
    actQuery.addQueryItem("oldest", oldestStr);
    actUrl.setQuery(actQuery);

    const QByteArray actResp = fetchIntervalsJsonSync(actUrl, cfg.apiKey, cancelRequested_);
    if (cancelRequested_.load()) {
        result.success = false;
        result.statusMessage = "Intervals.icu-synchronisatie geannuleerd.";
        QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
        return;
    }

    if (actResp.startsWith("ERROR:")) {
        result.success = false;
        result.statusMessage = "Activiteiten mislukt: " + QString::fromUtf8(actResp.mid(6));
        QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
        return;
    }

    const QJsonDocument actDoc = QJsonDocument::fromJson(actResp);
    if (!actDoc.isArray()) {
        result.success = false;
        result.statusMessage = "Onverwacht antwoord van Intervals.icu bij activiteiten.";
        QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
        return;
    }

    setProgressState(55, "Activiteiten en routes verwerken...");

    for (const QJsonValue& val : actDoc.array()) {
        if (cancelRequested_.load()) {
            break;
        }
        const QJsonObject obj = val.toObject();

        SyncedActivity act;
        act.id = obj.value("id").toVariant().toString();
        act.title = obj.value("name").toString("Activiteit");
        act.dateStr = obj.value("start_date_local").toString().left(10);
        act.sportType = obj.value("type").toString("Run");
        act.distanceKm = obj.value("distance").toDouble() / 1000.0;
        act.movingTimeSec = obj.value("moving_time").toInt();
        act.elevationGainM = obj.value("total_elevation_gain").toDouble();
        act.avgHrBpm = static_cast<int>(std::lround(obj.value("average_heartrate").toDouble()));

        result.activities.push_back(act);

        if (cfg.autoSyncRoutes && act.distanceKm >= 0.5) {
            SyncedRoute route;
            route.name = act.title;
            route.distanceKm = act.distanceKm;
            route.elevationGainM = act.elevationGainM;
            route.routeType = mapRouteType(act.sportType);
            route.source = QStringLiteral("Intervals.icu");
            result.routes.push_back(route);
        }
    }

    if (cfg.syncSleepWellness && !cancelRequested_.load()) {
        setProgressState(78, "Slaap-, HRV- en rusthartslagdata ophalen...");

        const QString newestStr = QDate::currentDate().addDays(1).toString("yyyy-MM-dd");
        QUrl wellUrl(QString("https://intervals.icu/api/v1/athlete/%1/wellness").arg(cfg.athleteId));
        QUrlQuery wellQuery;
        wellQuery.addQueryItem("oldest", oldestStr);
        wellQuery.addQueryItem("newest", newestStr);
        wellUrl.setQuery(wellQuery);

        const QByteArray wellResp = fetchIntervalsJsonSync(wellUrl, cfg.apiKey, cancelRequested_);
        if (!wellResp.startsWith("ERROR:")) {
            const QJsonDocument wellDoc = QJsonDocument::fromJson(wellResp);
            if (wellDoc.isArray()) {
                for (const QJsonValue& wVal : wellDoc.array()) {
                    const QJsonObject wObj = wVal.toObject();
                    SyncedWellness w;
                    w.dateStr = wObj.value("id").toString();
                    w.sleepScore = wObj.value("sleepScore").toInt();
                    w.sleepHours = wObj.value("sleepSecs").toDouble() / 3600.0;
                    w.restingHrBpm = wObj.value("restingHR").toInt();

                    double hrvVal = wObj.value("hrv").toDouble();
                    if (hrvVal <= 0.0) {
                        hrvVal = wObj.value("hrvSDNN").toDouble();
                    }
                    w.hrvMs = static_cast<int>(std::lround(hrvVal));

                    int bbVal = wObj.value("bodyBattery").toInt();
                    if (bbVal <= 0) {
                        bbVal = wObj.value("BodyBattery").toInt();
                    }
                    w.bodyBattery = bbVal;

                    if (w.sleepScore > 0 || w.sleepHours > 0.05 ||
                        w.restingHrBpm > 0 || w.hrvMs > 0 || w.bodyBattery > 0) {
                        result.wellness.push_back(w);
                    }
                }
            }
        }
    }

    setProgressState(94, "Gegevens wegschrijven naar data/...");
    // Altijd naar de echte map (nooit naar data/demo/), ook als de app nu in demo-modus draait.
    QDir().mkpath(DataLocation::realDataDir());
    HardwareSyncStorage::saveActivities(HardwareSyncStorage::realActivitiesFilePath(), result.activities);
    if (cfg.autoSyncRoutes) {
        HardwareSyncStorage::saveRoutes(HardwareSyncStorage::realRoutesFilePath(), result.routes);
    }
    if (cfg.syncSleepWellness) {
        HardwareSyncStorage::saveWellness(HardwareSyncStorage::realWellnessFilePath(), result.wellness);
    }

    result.success = true;
    result.statusMessage = QString("%1 activiteiten, %2 routes en %3 wellness-dagen opgehaald.")
                               .arg(result.activities.size())
                               .arg(result.routes.size())
                               .arg(result.wellness.size());

    QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
}

void HardwareSyncTab::runGpxImportWorker(QStringList filePaths, bool autoSyncRoutes) {
    SyncRunResult result;

    std::vector<SyncedActivity> combinedActivities;
    std::vector<SyncedRoute> combinedRoutes;
    std::vector<SyncedWellness> currentWellness;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        // In demo-modus beginnen we leeg: verzonnen gegevens horen niet in je echte lijst terecht te komen.
        if (!HardwareSyncStorage::usingDemoData()) {
            combinedActivities = activities_;
            combinedRoutes = routes_;
            currentWellness = wellness_;
        }
    }

    int importedCount = 0;
    QStringList errors;
    const int total = static_cast<int>(filePaths.size());

    for (int i = 0; i < total; ++i) {
        if (cancelRequested_.load()) {
            break;
        }

        const int pct = 10 + static_cast<int>((static_cast<double>(i) / std::max(1, total)) * 75.0);
        setProgressState(pct, QString("Lezen van %1 (%2/%3)...")
                                  .arg(QFileInfo(filePaths[i]).fileName())
                                  .arg(i + 1)
                                  .arg(total));

        SyncedActivity act;
        SyncedRoute route;
        bool hasRoute = false;
        QString err;

        if (parseGpxFile(filePaths[i], autoSyncRoutes, act, route, hasRoute, err)) {
            combinedActivities.insert(combinedActivities.begin(), act);
            if (hasRoute) {
                combinedRoutes.insert(combinedRoutes.begin(), route);
            }
            ++importedCount;
        } else {
            errors.push_back(QFileInfo(filePaths[i]).fileName() + ": " + err);
        }
    }

    if (cancelRequested_.load()) {
        result.success = false;
        result.statusMessage = "GPX-import geannuleerd.";
        QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
        return;
    }

    setProgressState(92, "Opslaan naar data/...");
    QDir().mkpath(DataLocation::realDataDir());
    HardwareSyncStorage::saveActivities(HardwareSyncStorage::realActivitiesFilePath(), combinedActivities);
    if (autoSyncRoutes) {
        HardwareSyncStorage::saveRoutes(HardwareSyncStorage::realRoutesFilePath(), combinedRoutes);
    }

    result.activities = std::move(combinedActivities);
    result.routes = std::move(combinedRoutes);
    result.wellness = std::move(currentWellness);

    if (importedCount > 0) {
        result.success = true;
        result.statusMessage = QString("%1 GPX-bestand(en) geïmporteerd.").arg(importedCount);
        if (!errors.isEmpty()) {
            result.statusMessage += " (Overgeslagen: " + errors.join("; ") + ")";
        }
    } else {
        result.success = false;
        result.statusMessage = errors.isEmpty()
                                   ? "Geen geldige GPX-gegevens gevonden."
                                   : errors.join(" | ");
    }

    QMetaObject::invokeMethod(this, [this, result]() { finishWorkOnUi(result); }, Qt::QueuedConnection);
}

void HardwareSyncTab::finishWorkOnUi(SyncRunResult result) {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (result.success) {
            activities_ = std::move(result.activities);
            routes_ = std::move(result.routes);
            wellness_ = std::move(result.wellness);
            lastSyncLbl_->setText(QDateTime::currentDateTime().toString("dd-MM HH:mm"));
        }
    }

    taskRunning_.store(false);
    cancelRequested_.store(false);
    syncIntervalsBtn_->setEnabled(true);
    importGpxBtn_->setEnabled(true);
    cancelBtn_->setEnabled(false);

    if (result.success) {
        progressBar_->setValue(100);
        stepLabel_->setText("Voltooid");
        refreshLists();
        GarminUiHelper::setStatus(statusLbl_, result.statusMessage);
    } else {
        stepLabel_->setText(result.statusMessage);
        GarminUiHelper::setStatus(statusLbl_, result.statusMessage, true);
    }
}

void HardwareSyncTab::setProgressState(int percent, const QString& stepText) {
    QMetaObject::invokeMethod(
        this,
        [this, percent, stepText]() {
            progressBar_->setValue(percent);
            stepLabel_->setText(stepText);
        },
        Qt::QueuedConnection);
}

void HardwareSyncTab::refreshLists() {
    activityList_->clear();
    for (const auto& a : activities_) {
        activityList_->addItem(a.summaryLine());
    }

    routeList_->clear();
    for (const auto& r : routes_) {
        routeList_->addItem(r.summaryLine());
    }

    wellnessList_->clear();
    for (const auto& w : wellness_) {
        wellnessList_->addItem(w.summaryLine());
    }

    activityCountLbl_->setText(QString::number(activities_.size()));
    routeCountLbl_->setText(QString::number(routes_.size()));
}

} // namespace endurancehub