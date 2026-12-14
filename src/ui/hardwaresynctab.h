#pragma once

#include "models/hardwaresyncmodels.h"
#include <QStringList>
#include <QWidget>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSpinBox;

namespace endurancehub {

class PsocLink;
class PsocPanel;

class HardwareSyncTab : public QWidget {
    Q_OBJECT

public:
    explicit HardwareSyncTab(QWidget* parent = nullptr);
    ~HardwareSyncTab() override;

    PsocLink* psocLink() const;   // verbinding met het PSoC-bord (voor MainWindow)

private slots:
    void onSaveIntervalsConfig();
    void onSyncIntervals();
    void onImportGpxFiles();
    void onCancelWork();
    void onClearSyncedData();

private:
    void runIntervalsWorker(IntervalsConfig cfg);
    void runGpxImportWorker(QStringList filePaths, bool autoSyncRoutes);
    void finishWorkOnUi(SyncRunResult result);
    void setProgressState(int percent, const QString& stepText);
    void refreshLists();

    IntervalsConfig intervalsCfg_;
    std::vector<SyncedActivity> activities_;
    std::vector<SyncedRoute> routes_;
    std::vector<SyncedWellness> wellness_;

    std::thread workerThread_;
    std::mutex stateMutex_;
    std::atomic<bool> cancelRequested_{false};
    std::atomic<bool> taskRunning_{false};

    QLineEdit* athleteIdEdit_;
    QLineEdit* apiKeyEdit_;
    QSpinBox* daysBackSpin_;
    QCheckBox* autoRoutesCheck_;
    QCheckBox* sleepWellnessCheck_;

    QPushButton* saveCfgBtn_;
    QPushButton* syncIntervalsBtn_;
    QPushButton* importGpxBtn_;
    QPushButton* cancelBtn_;
    QPushButton* clearBtn_;

    QProgressBar* progressBar_;
    QLabel* stepLabel_;
    QLabel* activityCountLbl_;
    QLabel* routeCountLbl_;
    QLabel* lastSyncLbl_;
    QListWidget* activityList_;
    QListWidget* routeList_;
    QListWidget* wellnessList_;
    QLabel* statusLbl_;
    PsocPanel* psocPanel_;
};

} // namespace endurancehub