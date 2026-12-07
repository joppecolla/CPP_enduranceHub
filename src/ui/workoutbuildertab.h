#ifndef ENDURANCEHUB_WORKOUTBUILDERTAB_H
#define ENDURANCEHUB_WORKOUTBUILDERTAB_H

#include <QWidget>
#include <vector>

#include "engines/ZoneCalculator.h"
#include "models/WorkoutPlan.h"
#include "models/WorkoutStorage.h"

class QDateEdit;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QStackedWidget;
class QTableWidget;
class QToolButton;
class QVBoxLayout;

namespace endurancehub {

class WorkoutProfileWidget;

// Workout-bouwer: overzicht "Mijn workouts", een editor met stapkaarten en herhalingen,
// en een scherm om de volgorde van de stappen te slepen.
class WorkoutBuilderTab : public QWidget {
    Q_OBJECT
public:
    explicit WorkoutBuilderTab(QWidget* parent = nullptr);

public slots:
    // Gekoppeld aan ZonesTab::thresholdPaceChanged: afstand -> tijd gebruikt je drempeltempo.
    void setThresholdPace(double secPerKm);

private slots:
    void showWorkoutList();
    void createNewWorkout();
    void openWorkout(int index);
    void saveWorkout();
    void cancelWorkoutEdits();
    void addStep();
    void addRepeat();
    void enterReorderMode();
    void confirmReorder();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    enum Page { ListPage = 0, EditorPage = 1, ReorderPage = 2 };

    QWidget* buildListPage();
    QWidget* buildEditorPage();
    QWidget* buildReorderPage();

    void refreshWorkoutTable();
    void rebuildSteps();
    QFrame* makeStepCard(int blockIdx, int stepIdx);
    QFrame* makeStepEditor(int blockIdx, int stepIdx);
    QFrame* makeRepeatBlock(int blockIdx);
    QToolButton* makeStepMenu(int blockIdx, int stepIdx);

    void startEditing(int blockIdx, int stepIdx);
    void stopEditing();
    void duplicateStep(int blockIdx, int stepIdx);
    void deleteStep(int blockIdx, int stepIdx);
    void duplicateWorkout(int index);
    void deleteWorkout(int index);

    void loadWorkouts();
    bool persistWorkouts(); // schrijft workouts_ naar data/workouts.txt
    void sortWorkouts();

    void updateSummaryAndProfile();
    void showStatus(QLabel* label, const QString& text, bool isError = false);

    ZoneCalculator zones_;
    WorkoutStorage storage_;
    std::vector<WorkoutPlan> workouts_; // opgeslagen workouts (nieuwste datum eerst)
    WorkoutPlan draft_;                 // workout die nu bewerkt wordt
    int editingWorkoutIndex_ = -1;      // -1 = nieuwe workout
    int editBlock_ = -1;                // stap die open staat in de editor
    int editStep_ = -1;

    QStackedWidget* pages_ = nullptr;

    // Overzicht
    QTableWidget* workoutTable_ = nullptr;
    QLabel* emptyListLabel_ = nullptr;
    QLabel* listStatusLabel_ = nullptr;

    // Editor
    QLineEdit* nameEdit_ = nullptr;
    QDateEdit* dateEdit_ = nullptr;
    QLabel* summaryLabel_ = nullptr;
    QLabel* editorStatusLabel_ = nullptr;
    WorkoutProfileWidget* profile_ = nullptr;
    QVBoxLayout* stepsLayout_ = nullptr;
    QPlainTextEdit* notesEdit_ = nullptr;

    // Volgorde wijzigen
    QListWidget* reorderList_ = nullptr;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTBUILDERTAB_H
