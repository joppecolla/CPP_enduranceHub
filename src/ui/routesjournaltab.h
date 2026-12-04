#pragma once

#include <QString>
#include <QWidget>
#include <vector>

#include "models/HardwareSyncModels.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTextEdit;

namespace endurancehub {

class RouteMapWidget;

struct JournalEntry {
    QString dateStr;
    QString sessionTitle;
    QString componentType;
    QString matchedRoute;
    int rpe = 5;
    QString feeling;
    QString notes;

    QString summaryLine() const;
};

class RoutesJournalTab : public QWidget {
    Q_OBJECT

public:
    explicit RoutesJournalTab(QWidget* parent = nullptr);

private slots:
    void onReloadRoutes();
    void onMatchRoutes();
    void onMatchedRouteSelected(int row);
    void onAttachGpxToSelectedRoute();
    void onSaveJournalEntry();
    void onDeleteSelectedEntry();
    void onJournalSelectionChanged();

private:
    static QString journalFilePath();
    std::vector<JournalEntry> loadJournal() const;
    void saveJournal(const std::vector<JournalEntry>& entries) const;
    void refreshRouteCombo();
    void refreshJournalList();

    std::vector<SyncedRoute> routes_;
    std::vector<JournalEntry> journalEntries_;

    // Route matching & kaart widgets
    QDoubleSpinBox* targetDistSpin_{nullptr};
    QDoubleSpinBox* marginKmSpin_{nullptr};
    QSpinBox* maxElevSpin_{nullptr};
    QComboBox* routeTypeFilterCombo_{nullptr};
    QPushButton* reloadRoutesBtn_{nullptr};
    QPushButton* matchRoutesBtn_{nullptr};
    QPushButton* attachGpxBtn_{nullptr};
    QListWidget* matchedRoutesList_{nullptr};
    QLabel* routeMatchSummaryLbl_{nullptr};
    QLabel* routeProfileLbl_{nullptr};
    RouteMapWidget* routeMapWidget_{nullptr};

    // Journal widgets
    QLineEdit* sessionTitleEdit_{nullptr};
    QComboBox* componentCombo_{nullptr};
    QComboBox* routeLinkCombo_{nullptr};
    QSpinBox* rpeSpin_{nullptr};
    QComboBox* feelingCombo_{nullptr};
    QTextEdit* notesEdit_{nullptr};
    QPushButton* saveEntryBtn_{nullptr};
    QPushButton* deleteEntryBtn_{nullptr};
    QListWidget* journalList_{nullptr};
    QLabel* detailViewLbl_{nullptr};
    QLabel* statusLbl_{nullptr};
};

} // namespace endurancehub