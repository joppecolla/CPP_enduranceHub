#ifndef ENDURANCEHUB_WORKOUTBUILDERTAB_H
#define ENDURANCEHUB_WORKOUTBUILDERTAB_H

#include <QWidget>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QEvent;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QVBoxLayout;

namespace endurancehub {

class WorkoutBarWidget;

class WorkoutBuilderTab : public QWidget {
    Q_OBJECT
public:
    enum class DurationMode {
        LapButton,
        TimeMinutes,
        DistanceKm
    };

    enum class TargetMode {
        NoTarget,
        HeartRateZone,
        PaceZone
    };

    struct GarminStep {
        QString stepType;
        QString notes;
        DurationMode durationMode = DurationMode::LapButton;
        double durationValue = 1.0;
        TargetMode targetMode = TargetMode::NoTarget;
        int targetValue = 2;
        int repeatCount = 1;
        bool isRepeatGroup = false;
        QString colorHex = "#007cc3";
    };

    explicit WorkoutBuilderTab(QWidget* parent = nullptr);

private slots:
    void selectStep(int index);
    void applyStepEditorOk();
    void addNewStep();
    void addRepeatGroup();
    void enterReorderMode();
    void cancelReorderMode();
    void confirmReorderMode();
    void saveWorkout();
    void cancelWorkoutEdits();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuildStepCards();
    void populateEditorFromStep(int index);
    void refreshReorderRows();
    void updateWorkoutBar();
    void showBannerStatus(const QString& text, const QString& bgHex, const QString& fgHex);

    QLineEdit* workoutTitleEdit_;
    QPushButton* cancelWorkoutBtn_;
    QPushButton* saveWorkoutBtn_;
    QLabel* statusBanner_;
    QLabel* summaryLabel_;

    WorkoutBarWidget* workoutBar_;

    QStackedWidget* mainModeStack_;
    QVBoxLayout* stepsListLayout_;
    QFrame* stepEditorBox_;
    QLabel* editingHeaderLabel_;
    QComboBox* editorStepType_;
    QLineEdit* editorNotes_;
    QComboBox* editorDurationMode_;
    QDoubleSpinBox* editorDurationValue_;
    QLabel* editorDurationValueLabel_;
    QComboBox* editorTargetMode_;
    QSpinBox* editorTargetValue_;
    QLabel* editorTargetValueLabel_;
    QPushButton* editorOkBtn_;

    QPushButton* addStepBtn_;
    QPushButton* addRepeatBtn_;
    QPushButton* reorderBtn_;
    QLineEdit* workoutNotesEdit_;

    QVBoxLayout* reorderListLayout_;
    QPushButton* reorderCancelBtn_;
    QPushButton* reorderOkBtn_;

    std::vector<GarminStep> steps_;
    std::vector<GarminStep> savedSnapshot_;
    std::vector<GarminStep> reorderDraft_;
    int selectedStepIndex_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTBUILDERTAB_H