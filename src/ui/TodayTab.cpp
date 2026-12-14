#include "ui/TodayTab.h"

#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSizePolicy>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "models/hardwaresyncmodels.h"
#include "models/WorkoutLibrary.h"
#include "ui/garminUiHelper.h"
#include "ui/readinessgauge.h"
#include "ui/garmincards.h"
#include "ui/sleepdialog.h"

namespace endurancehub {

namespace {

struct RecoveryMetrics {
    int hrvDiffMs{0};
    double hrvDiffPct{0.0};
    int hrvAdj{0};
    int readiness{50};
};

RecoveryMetrics computeRecovery(int sleepScore, int bb, int fatigue, int hrv, int baseline, int workoutIdx) {
    const int safeBase = std::max(1, baseline);
    const int diffMs = hrv - safeBase;
    const double diffPct = (static_cast<double>(diffMs) / static_cast<double>(safeBase)) * 100.0;
    const int adj = std::clamp(static_cast<int>(std::round(diffPct * 0.45)), -12, 10);
    const int ready = std::clamp(
        static_cast<int>(sleepScore * 0.50 + bb * 0.50) - static_cast<int>(fatigue * 0.35) +
            adj + (workoutIdx == 3 ? 5 : 0),
        5, 100);
    return {diffMs, diffPct, adj, ready};
}

QString formatHoursToDuration(double hours) {
    if (hours <= 0.05) {
        return {};
    }
    const int totalMins = static_cast<int>(std::lround(hours * 60.0));
    const int h = totalMins / 60;
    const int m = totalMins % 60;
    return QString("%1u %2m").arg(h).arg(m, 2, 10, QLatin1Char('0'));
}

int estimateSleepScoreFromHours(double hours) {
    return std::clamp(static_cast<int>(std::lround((hours / 8.0) * 85.0)), 25, 100);
}

} // namespace

TodayTab::TodayTab(QWidget* parent)
    : QWidget(parent),
    gauge_(new ReadinessGauge),
    sleepCard_(new SlaapscoreCard),
    bodyBatteryCard_(new BodyBatteryCard),
    sleepSpin_(GarminUiHelper::makeSpinBox(0, 100, 78, "", 125)),
    fatigueSpin_(GarminUiHelper::makeSpinBox(0, 100, 35, "", 125)),
    hrvSpin_(GarminUiHelper::makeSpinBox(10, 250, 62, " ms", 125)),
    hrvBaselineSpin_(GarminUiHelper::makeSpinBox(10, 250, 65, " ms", 125)),
    workoutTypeCombo_(GarminUiHelper::makeComboBox(
        {"Duurloop (LSD)", "Drempel / Tempo", "Interval", "Herstel", "Fietstraining"}, 180)),
    durationSpin_(GarminUiHelper::makeSpinBox(10, 240, 60, " min", 130)),
    recalcBtn_(GarminUiHelper::makeSecondaryButton("Bereken gereedheid")),
    savedWorkoutCombo_(GarminUiHelper::makeComboBox({}, 190)),
    gapHoursSpin_(GarminUiHelper::makeSpinBox(0, 96, 24, " u", 125)),
    evalB2bBtn_(GarminUiHelper::makeSecondaryButton("Check back-to-back")),
    b2bResultLabel_(new QLabel("Nog geen back-to-back sessie gecontroleerd.")),
    syncWellnessBtn_(GarminUiHelper::makeSecondaryButton("Haal wellness uit sync")),
    editSleepBtn_(GarminUiHelper::makeSecondaryButton("Ochtend-check-in")),
    statusLabel_(new QLabel) {
    QSettings settings("EnduranceHub", "TodayTab");
    hrvBaselineSpin_->setValue(std::clamp(settings.value("hrvBaselineMs", 65).toInt(), 10, 250));
    hrvSpin_->setValue(std::clamp(settings.value("hrvLastMs", 62).toInt(), 10, 250));

    sleepHistory_ = SleepStorage::last7Days();
    SleepEntry todayEntry{};
    bool loadedSleep = false;

    if (SleepStorage::hasTodayEntry(todayEntry)) {
        sleepScore_ = std::clamp(todayEntry.score, 0, 100);
        if (!todayEntry.duration.isEmpty()) sleepDuration_ = todayEntry.duration;
        sleepSource_ = "Vastgezet voor vandaag";
        loadedSleep = true;
    }

    // Alleen slaap van vandaag uit de sync telt als "geladen"; HRV of Body Battery alleen is niet genoeg.
    bool syncedSleep = false;
    tryApplySyncedWellness(!loadedSleep, &syncedSleep);
    if (syncedSleep) {
        loadedSleep = true;
    }

    if (!loadedSleep) {
        for (int i = sleepHistory_.size() - 1; i >= 0; --i) {
            if (sleepHistory_[i].score > 0) {
                sleepScore_ = std::clamp(sleepHistory_[i].score, 0, 100);
                if (!sleepHistory_[i].duration.isEmpty() && sleepHistory_[i].duration != "-") {
                    sleepDuration_ = sleepHistory_[i].duration;
                }
                sleepSource_ = "Laatste bekende slaapscore";
                break;
            }
        }
    }

    for (const std::string& name : WorkoutLibrary::presetNames()) {
        savedWorkoutCombo_->addItem(QString::fromStdString(name));
    }

    sleepSpin_->setEnabled(false);
    sleepSpin_->setValue(sleepScore_);
    b2bResultLabel_->setWordWrap(true);
    b2bResultLabel_->setProperty("mutedText", true);

    for (QWidget* w : {static_cast<QWidget*>(gauge_),
                       static_cast<QWidget*>(sleepCard_),
                       static_cast<QWidget*>(bodyBatteryCard_)}) {
        w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }

    auto* readinessScoreLbl = new QLabel("--");
    readinessScoreLbl->setProperty("metricAccent", true);
    auto* readinessBadge = GarminUiHelper::makeBadge("Gemiddeld", GarminUiHelper::BadgeTone::Neutral);
    auto* readinessSubLbl = new QLabel;
    readinessSubLbl->setWordWrap(true);
    readinessSubLbl->setProperty("mutedText", true);

    auto* readinessTop = new QHBoxLayout;
    readinessTop->addWidget(readinessScoreLbl);
    readinessTop->addStretch();
    readinessTop->addWidget(readinessBadge);

    auto* readinessLay = new QVBoxLayout;
    readinessLay->setSpacing(8);
    readinessLay->addLayout(readinessTop);
    readinessLay->addWidget(gauge_, 0, Qt::AlignHCenter);
    readinessLay->addWidget(readinessSubLbl);
    QFrame* readinessCard = GarminUiHelper::makeCard("Gereedheid", readinessLay);

    auto* hrvValLbl = new QLabel("-- ms");
    hrvValLbl->setProperty("metricValue", true);
    auto* hrvBadge = GarminUiHelper::makeBadge("Op basislijn", GarminUiHelper::BadgeTone::Neutral);
    auto* hrvBaseLbl = new QLabel;
    hrvBaseLbl->setProperty("mutedText", true);
    auto* hrvDeltaLbl = new QLabel;
    hrvDeltaLbl->setWordWrap(true);
    hrvDeltaLbl->setProperty("mutedText", true);

    auto* hrvTop = new QHBoxLayout;
    hrvTop->addWidget(hrvValLbl);
    hrvTop->addStretch();
    hrvTop->addWidget(hrvBadge);

    auto* hrvLay = new QVBoxLayout;
    hrvLay->setSpacing(6);
    hrvLay->addLayout(hrvTop);
    hrvLay->addWidget(hrvBaseLbl);
    hrvLay->addWidget(hrvDeltaLbl);
    QFrame* hrvCard = GarminUiHelper::makeCard("HRV & Basislijn", hrvLay);

    auto* load7dLbl = new QLabel("--");
    load7dLbl->setProperty("metricValue", true);
    auto* acwrLbl = new QLabel("--");
    acwrLbl->setProperty("metricAccent", true);
    auto* loadNoteLbl = new QLabel;
    loadNoteLbl->setWordWrap(true);
    loadNoteLbl->setProperty("mutedText", true);

    auto* loadSplit = new QHBoxLayout;
    auto* leftLoad = new QVBoxLayout;
    leftLoad->addWidget(GarminUiHelper::makeSectionLabel("7D Belasting"));
    leftLoad->addWidget(load7dLbl);
    auto* rightLoad = new QVBoxLayout;
    rightLoad->addWidget(GarminUiHelper::makeSectionLabel("ACWR"));
    rightLoad->addWidget(acwrLbl);
    loadSplit->addLayout(leftLoad);
    loadSplit->addLayout(rightLoad);

    auto* loadLay = new QVBoxLayout;
    loadLay->setSpacing(8);
    loadLay->addLayout(loadSplit);
    loadLay->addWidget(loadNoteLbl);
    QFrame* trainingLoadCard = GarminUiHelper::makeCard("Trainingsbelasting", loadLay);

    auto* sessionValLbl = new QLabel("--");
    sessionValLbl->setProperty("metricValue", true);
    auto* statusBadge = GarminUiHelper::makeBadge("Behoud", GarminUiHelper::BadgeTone::Info);
    auto* sessionSubLbl = new QLabel;
    sessionSubLbl->setWordWrap(true);
    sessionSubLbl->setProperty("mutedText", true);

    auto* sessionTop = new QHBoxLayout;
    sessionTop->addWidget(sessionValLbl);
    sessionTop->addStretch();
    sessionTop->addWidget(statusBadge);

    auto* sessionLay = new QVBoxLayout;
    sessionLay->setSpacing(8);
    sessionLay->addLayout(sessionTop);
    sessionLay->addWidget(sessionSubLbl);
    QFrame* sessionCard = GarminUiHelper::makeCard("Geplande sessie & status", sessionLay);

    auto* coachTitleLbl = new QLabel;
    coachTitleLbl->setProperty("cardTitle", true);
    auto* coachBodyLbl = new QLabel;
    coachBodyLbl->setWordWrap(true);
    coachBodyLbl->setProperty("mutedText", true);

    auto* coachLay = new QVBoxLayout;
    coachLay->setSpacing(6);
    coachLay->addWidget(coachTitleLbl);
    coachLay->addWidget(coachBodyLbl);
    QFrame* coachCard = GarminUiHelper::makeCard("Coachadvies", coachLay);

    auto* inputGrid = new QGridLayout;
    inputGrid->setHorizontalSpacing(10);
    inputGrid->setVerticalSpacing(10);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("Slaap (sync/vast):"), 0, 0);
    inputGrid->addWidget(sleepSpin_, 0, 1);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("Vermoeidheid:"), 0, 2);
    inputGrid->addWidget(fatigueSpin_, 0, 3);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("HRV vandaag:"), 1, 0);
    inputGrid->addWidget(hrvSpin_, 1, 1);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("HRV basislijn:"), 1, 2);
    inputGrid->addWidget(hrvBaselineSpin_, 1, 3);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("Type sessie:"), 2, 0);
    inputGrid->addWidget(workoutTypeCombo_, 2, 1);
    inputGrid->addWidget(GarminUiHelper::makeSectionLabel("Duur sessie:"), 2, 2);
    inputGrid->addWidget(durationSpin_, 2, 3);

    auto* btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);
    btnRow->addWidget(recalcBtn_);
    btnRow->addWidget(syncWellnessBtn_);
    btnRow->addWidget(editSleepBtn_);
    btnRow->addStretch();

    auto* inputLay = new QVBoxLayout;
    inputLay->setSpacing(12);
    inputLay->addLayout(inputGrid);
    inputLay->addLayout(btnRow);
    QFrame* inputCard = GarminUiHelper::makeCard("Dagelijkse invoer", inputLay);

    auto* b2bGrid = new QGridLayout;
    b2bGrid->setHorizontalSpacing(10);
    b2bGrid->setVerticalSpacing(10);
    b2bGrid->addWidget(GarminUiHelper::makeSectionLabel("Volgende workout:"), 0, 0);
    b2bGrid->addWidget(savedWorkoutCombo_, 0, 1);
    b2bGrid->addWidget(GarminUiHelper::makeSectionLabel("Uren ertussen:"), 1, 0);
    b2bGrid->addWidget(gapHoursSpin_, 1, 1);

    auto* b2bLay = new QVBoxLayout;
    b2bLay->setSpacing(10);
    b2bLay->addLayout(b2bGrid);
    b2bLay->addWidget(evalB2bBtn_, 0, Qt::AlignLeft);
    b2bLay->addWidget(b2bResultLabel_);
    QFrame* b2bCard = GarminUiHelper::makeCard("Back-to-back check", b2bLay);

    auto* upperGrid = new QGridLayout;
    upperGrid->setSpacing(16);
    upperGrid->addWidget(readinessCard, 0, 0);
    upperGrid->addWidget(bodyBatteryCard_, 0, 1);
    upperGrid->addWidget(sleepCard_, 1, 0);
    upperGrid->addWidget(hrvCard, 1, 1);
    upperGrid->setColumnStretch(0, 1);
    upperGrid->setColumnStretch(1, 1);

    auto* lowerGrid = new QGridLayout;
    lowerGrid->setSpacing(16);
    lowerGrid->addWidget(trainingLoadCard, 0, 0);
    lowerGrid->addWidget(sessionCard, 0, 1);
    lowerGrid->addWidget(inputCard, 1, 0);
    lowerGrid->addWidget(b2bCard, 1, 1);
    lowerGrid->addWidget(coachCard, 2, 0, 1, 2);
    lowerGrid->setColumnStretch(0, 1);
    lowerGrid->setColumnStretch(1, 1);

    auto* mainLay = new QVBoxLayout;
    mainLay->setContentsMargins(18, 18, 18, 22);
    mainLay->setSpacing(16);
    mainLay->addLayout(upperGrid);
    mainLay->addLayout(lowerGrid);
    mainLay->addWidget(statusLabel_);
    mainLay->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLay);

    auto syncDashboard = [=]() {
        const int hrv = hrvSpin_->value();
        const int baseline = std::max(1, hrvBaselineSpin_->value());
        const int fatigue = fatigueSpin_->value();
        const int duration = durationSpin_->value();
        const int bb = bodyBatteryCard_->value();

        QSettings s("EnduranceHub", "TodayTab");
        s.setValue("hrvLastMs", hrv);
        s.setValue("hrvBaselineMs", baseline);

        const RecoveryMetrics m = computeRecovery(
            sleepScore_, bb, fatigue, hrv, baseline, workoutTypeCombo_->currentIndex());

        // De sessie wordt een echt Workout-object; calculateLoad() kiest via de virtuele functie
        // automatisch de formule van IntervalWorkout of LsdWorkout.
        const std::unique_ptr<Workout> session = WorkoutLibrary::fromSession(workoutTypeCombo_->currentIndex(), duration);
        const int sessionLoad = static_cast<int>(std::lround(session->calculateLoad()));
        const int load7d = 260 + sessionLoad;
        const double acwr = static_cast<double>(load7d) / 310.0;

        QString rLabel = "Gemiddeld";
        auto rTone = GarminUiHelper::BadgeTone::Neutral;
        if (m.readiness >= 78) {
            rLabel = "Hoog klaar";
            rTone = GarminUiHelper::BadgeTone::Success;
        } else if (m.readiness >= 55) {
            rLabel = "Matig klaar";
            rTone = GarminUiHelper::BadgeTone::Info;
        } else {
            rLabel = "Herstel nodig";
            rTone = GarminUiHelper::BadgeTone::Warning;
        }

        readinessScoreLbl->setText(QString("%1 / 100").arg(m.readiness));
        readinessBadge->setText(rLabel);
        GarminUiHelper::setBadgeTone(readinessBadge, rTone);
        readinessSubLbl->setText(QString("Slaap %1/100 • BB %2 • HRV %3 ms (basis %4 ms) • %5")
                                     .arg(sleepScore_).arg(bb).arg(hrv).arg(baseline).arg(sleepSource_));
        gauge_->setScore(m.readiness);
        readiness_ = m.readiness;
        emit readinessChanged(m.readiness);
        sleepCard_->updateData(sleepScore_, sleepDuration_, sleepHistory_);

        hrvValLbl->setText(QString("%1 ms").arg(hrv));
        hrvBaseLbl->setText(QString("Basislijn: %1 ms").arg(baseline));
        hrvDeltaLbl->setText(QString("Verschil: %1%2 ms (%3%4%) • Bijdrage: %5%6")
                                 .arg(m.hrvDiffMs >= 0 ? "+" : "").arg(m.hrvDiffMs)
                                 .arg(m.hrvDiffPct >= 0.0 ? "+" : "").arg(QString::number(m.hrvDiffPct, 'f', 1))
                                 .arg(m.hrvAdj >= 0 ? "+" : "").arg(m.hrvAdj));
        if (m.hrvDiffPct >= 5.0) {
            hrvBadge->setText("Boven basislijn");
            GarminUiHelper::setBadgeTone(hrvBadge, GarminUiHelper::BadgeTone::Success);
        } else if (m.hrvDiffPct <= -10.0) {
            hrvBadge->setText("Onder basislijn");
            GarminUiHelper::setBadgeTone(hrvBadge, GarminUiHelper::BadgeTone::Warning);
        } else {
            hrvBadge->setText("Op basislijn");
            GarminUiHelper::setBadgeTone(hrvBadge, GarminUiHelper::BadgeTone::Info);
        }

        load7dLbl->setText(QString("%1").arg(load7d));
        acwrLbl->setText(QString::number(acwr, 'f', 2));
        loadNoteLbl->setText(acwr <= 1.25 ? "Binnen optimale belastingzone" : "Verhoogde belasting — let op herstel");

        sessionValLbl->setText(QString("%1 min").arg(duration));
        if (acwr > 1.30) {
            statusBadge->setText("Overbelast");
            GarminUiHelper::setBadgeTone(statusBadge, GarminUiHelper::BadgeTone::Warning);
        } else if (m.readiness >= 75) {
            statusBadge->setText("Productief");
            GarminUiHelper::setBadgeTone(statusBadge, GarminUiHelper::BadgeTone::Success);
        } else {
            statusBadge->setText("Behoud");
            GarminUiHelper::setBadgeTone(statusBadge, GarminUiHelper::BadgeTone::Info);
        }
        sessionSubLbl->setText(QString("Sessie: %1 • Geschatte belasting: %2")
                                   .arg(workoutTypeCombo_->currentText()).arg(sessionLoad));

        if (m.readiness >= 75 && m.hrvDiffPct > -10.0) {
            coachTitleLbl->setText("Klaar voor kwaliteit");
            coachBodyLbl->setText("Slaap, HRV en belasting wijzen op voldoende herstel voor een gerichte sessie.");
        } else if (m.readiness >= 55) {
            coachTitleLbl->setText("Controleer intensiteit");
            coachBodyLbl->setText("Houd duurlopen in Z2 en let op HRV/vermoeidheid bij zware drempel- of intervalblokken.");
        } else {
            coachTitleLbl->setText("Prioriteit aan herstel");
            coachBodyLbl->setText("Gereedheid of HRV wijst op extra herstelbehoefte; kies bij voorkeur voor rust of Z1/Z2.");
        }

        GarminUiHelper::setStatus(statusLabel_,
                                  QString("Bijgewerkt • Gereedheid %1/100 • HRV %2/%3 ms")
                                      .arg(m.readiness).arg(hrv).arg(baseline));
    };

    connect(recalcBtn_, &QPushButton::clicked, this, syncDashboard);
    connect(syncWellnessBtn_, &QPushButton::clicked, this, &TodayTab::onSyncWellnessFromIntervals);
    connect(hrvSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [syncDashboard](int) { syncDashboard(); });
    connect(hrvBaselineSpin_, QOverload<int>::of(&QSpinBox::valueChanged), this, [syncDashboard](int) { syncDashboard(); });
    connect(bodyBatteryCard_, &BodyBatteryCard::bodyBatteryChanged, this, [syncDashboard](int) { syncDashboard(); });

    connect(editSleepBtn_, &QPushButton::clicked, this, [this, syncDashboard]() {
        SleepDialog dialog(this);
        if (dialog.exec() == QDialog::Accepted) {
            sleepScore_ = std::clamp(dialog.score(), 0, 100);
            if (!dialog.duration().isEmpty()) sleepDuration_ = dialog.duration();
            SleepStorage::saveTodayEntry(sleepScore_, sleepDuration_);
            sleepHistory_ = SleepStorage::last7Days();
            sleepSource_ = "Vastgezet via slaapdialoog";
            sleepSpin_->setValue(sleepScore_);
            syncDashboard();
        }
    });

    connect(evalB2bBtn_, &QPushButton::clicked, this, &TodayTab::onEvaluateBackToBack);

    syncDashboard();
}

bool TodayTab::tryApplySyncedWellness(bool overwriteTodayStorage, bool* sleepApplied) {
    if (sleepApplied) *sleepApplied = false;

    const auto wellness = HardwareSyncStorage::loadWellness(HardwareSyncStorage::wellnessFilePath());
    if (wellness.empty()) {
        return false;
    }

    // Bug-ticket #6: enkel de slaap van VANDAAG telt als slaap van vandaag. Zonder sync van vandaag
    // wordt de slaap van gisteren dus niet meer als die van vandaag getoond of bewaard.
    bool appliedSleep = false;
    if (const SyncedWellness* sleep = HardwareSyncStorage::findSleepForDay(wellness, QDate::currentDate())) {
        const QString formattedDur = formatHoursToDuration(sleep->sleepHours);
        if (!formattedDur.isEmpty()) {
            sleepDuration_ = formattedDur;
        }

        const int resolvedScore = (sleep->sleepScore > 0)
                                      ? std::clamp(sleep->sleepScore, 0, 100)
                                      : estimateSleepScoreFromHours(sleep->sleepHours);
        sleepScore_ = resolvedScore;
        sleepSource_ = QString("Intervals.icu (%1)").arg(sleep->dateStr);
        if (sleepSpin_) {
            sleepSpin_->setValue(sleepScore_);
        }

        if (overwriteTodayStorage) {
            SleepStorage::saveTodayEntry(sleepScore_, sleepDuration_);
            sleepHistory_ = SleepStorage::last7Days();
        }
        appliedSleep = true;
    }
    if (sleepApplied) *sleepApplied = appliedSleep;

    int latestHrv = 0;
    int hrvSum = 0;
    int hrvCount = 0;
    int latestBb = 0;

    for (const auto& w : wellness) {
        if (w.hrvMs > 0) {
            latestHrv = w.hrvMs;
            hrvSum += w.hrvMs;
            ++hrvCount;
        }
        if (w.bodyBattery > 0) {
            latestBb = w.bodyBattery;
        }
    }

    if (latestHrv > 0 && hrvSpin_) {
        hrvSpin_->setValue(std::clamp(latestHrv, 10, 250));
    }
    if (hrvCount > 0 && hrvBaselineSpin_) {
        const int avgBaseline = static_cast<int>(std::lround(static_cast<double>(hrvSum) / hrvCount));
        hrvBaselineSpin_->setValue(std::clamp(avgBaseline, 10, 250));
    }
    return appliedSleep || latestHrv > 0 || latestBb > 0;
}

bool TodayTab::hasTodaySleepData() const {
    SleepEntry todayEntry{};
    if (SleepStorage::hasTodayEntry(todayEntry) && todayEntry.score > 0) {
        return true;
    }

    const auto wellness = HardwareSyncStorage::loadWellness(HardwareSyncStorage::wellnessFilePath());
    return HardwareSyncStorage::findSleepForDay(wellness, QDate::currentDate()) != nullptr;
}

void TodayTab::onSyncWellnessFromIntervals() {
    bool sleepApplied = false;
    if (tryApplySyncedWellness(true, &sleepApplied)) {
        refreshDashboard();
        if (sleepApplied) {
            GarminUiHelper::setStatus(
                statusLabel_,
                QString("Wellness overgenomen uit sync: slaap %1/100 (%2) • HRV %3 ms (basis %4 ms).")
                    .arg(sleepScore_)
                    .arg(sleepDuration_)
                    .arg(hrvSpin_->value())
                    .arg(hrvBaselineSpin_->value()));
        } else {
            GarminUiHelper::setStatus(
                statusLabel_,
                QString("Nog geen slaapdata van vandaag in de sync. HRV %1 ms (basis %2 ms) is wel overgenomen.")
                    .arg(hrvSpin_->value())
                    .arg(hrvBaselineSpin_->value()));
        }
    } else {
        GarminUiHelper::setStatus(
            statusLabel_,
            "Geen wellness-data gevonden in synced_wellness.txt. Synchroniseer eerst in Hardware & Sync.",
            true);
    }
}

void TodayTab::checkAndPromptDailySleep() {
    bool sleepApplied = false;
    if (tryApplySyncedWellness(true, &sleepApplied)) {
        refreshDashboard();
    }
    // Zonder slaap van vandaag in de sync gaan we door naar de ochtend-check-in hieronder.
    if (sleepApplied) return;

    SleepEntry todayEntry{};
    if (SleepStorage::hasTodayEntry(todayEntry)) {
        sleepScore_ = std::clamp(todayEntry.score, 0, 100);
        if (!todayEntry.duration.isEmpty()) sleepDuration_ = todayEntry.duration;
        sleepHistory_ = SleepStorage::last7Days();
        sleepSource_ = "Vastgezet voor vandaag";
        if (sleepSpin_) sleepSpin_->setValue(sleepScore_);
        if (recalcBtn_) recalcBtn_->click();
        return;
    }

    SleepDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        sleepScore_ = std::clamp(dialog.score(), 0, 100);
        if (!dialog.duration().isEmpty()) sleepDuration_ = dialog.duration();
        SleepStorage::saveTodayEntry(sleepScore_, sleepDuration_);
        sleepHistory_ = SleepStorage::last7Days();
        sleepSource_ = "Vastgezet via ochtend check-in";
        if (sleepSpin_) sleepSpin_->setValue(sleepScore_);
        if (recalcBtn_) recalcBtn_->click();
    } else {
        GarminUiHelper::setStatus(statusLabel_, "Slaapscore overgeslagen; huidige waarde behouden.");
    }
}

void TodayTab::onRecalculate() { if (recalcBtn_) recalcBtn_->click(); }
void TodayTab::onEvaluateBackToBack() {
    // Plan = sessie van vandaag + gekozen volgende workout, beide als Workout-object.
    // De lijst mengt IntervalWorkout en LsdWorkout; de engine werkt enkel met de Workout-interface.
    std::vector<std::unique_ptr<Workout>> plan;
    plan.push_back(WorkoutLibrary::fromSession(workoutTypeCombo_->currentIndex(), durationSpin_->value()));
    plan.push_back(WorkoutLibrary::createPreset(savedWorkoutCombo_->currentIndex()));

    RecoverySnapshot snapshot;
    snapshot.bodyBattery = static_cast<std::uint8_t>(std::clamp(bodyBatteryCard_->value(), 0, 100));
    snapshot.sleepScore = static_cast<std::uint8_t>(std::clamp(sleepScore_, 0, 100));
    snapshot.soreness = static_cast<std::uint8_t>(std::clamp(1 + fatigueSpin_->value() / 25, 1, 5));

    try {
        const DoubleSessionAdvice advice =
            engine_.evaluateDoubleSession(*plan[0], *plan[1], gapHoursSpin_->value(), snapshot);
        const double combinedLoad = engine_.totalLoad(plan);

        QString verdict = "Goed";
        if (advice.verdict == Verdict::Caution) verdict = "Opgelet";
        else if (advice.verdict == Verdict::NotAdvised) verdict = "Niet aangeraden";

        b2bResultLabel_->setText(QString("%1: %2\nGezamenlijke belasting van beide trainingen: %3.")
                                     .arg(verdict, QString::fromStdString(advice.reason))
                                     .arg(static_cast<int>(std::lround(combinedLoad))));
        GarminUiHelper::setStatus(statusLabel_, "Back-to-back advies bijgewerkt.");
    } catch (const std::invalid_argument& ex) {
        b2bResultLabel_->setText(QString("Kon geen advies berekenen: %1").arg(ex.what()));
    }
}
void TodayTab::onEditSleepClicked() { if (editSleepBtn_) editSleepBtn_->click(); }
void TodayTab::refreshDashboard() { if (recalcBtn_) recalcBtn_->click(); }

void TodayTab::applySleepScore(int score, const QString& sourceNote) {
    sleepScore_ = std::clamp(score, 0, 100);
    sleepSource_ = sourceNote;
    if (sleepSpin_) sleepSpin_->setValue(sleepScore_);
    refreshDashboard();
}

} // namespace endurancehub