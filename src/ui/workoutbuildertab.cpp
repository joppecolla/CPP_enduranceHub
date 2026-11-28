#include "ui/WorkoutBuilderTab.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <vector>

namespace endurancehub {

class WorkoutBarWidget : public QWidget {
public:
    struct Segment {
        QString label;
        double minutes;
        QColor color;
        int index;
    };

    explicit WorkoutBarWidget(QWidget* parent = nullptr) : QWidget(parent), selectedIndex_(0) {
        setFixedHeight(34);
    }

    void setSegments(const std::vector<Segment>& segs, int selectedIdx) {
        segments_ = segs;
        selectedIndex_ = selectedIdx;
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        if (segments_.empty()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#e2e8f0"));
            p.drawRoundedRect(rect(), 6, 6);
            return;
        }

        double total = 0.0;
        for (const auto& s : segments_) {
            total += qMax(2.0, s.minutes);
        }

        const double gap = 5.0;
        const double totalGaps = gap * static_cast<double>(segments_.size() - 1);
        const double availW = qMax(12.0, static_cast<double>(width()) - totalGaps);

        double x = 0.0;
        for (const auto& s : segments_) {
            const double w = (qMax(2.0, s.minutes) / total) * availW;
            QRectF r(x, 0.0, w, static_cast<double>(height()));
            p.setPen(Qt::NoPen);
            p.setBrush(s.color);
            p.drawRoundedRect(r, 5, 5);

            if (s.index == selectedIndex_) {
                p.setPen(QPen(QColor("#0f172a"), 2.0));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(1, 1, -1, -1), 5, 5);
            }

            if (w >= 44.0) {
                p.setPen(Qt::white);
                QFont f = font();
                f.setPointSize(8);
                f.setBold(true);
                p.setFont(f);
                p.drawText(r, Qt::AlignCenter, QString::number(qRound(s.minutes)) + "m");
            }
            x += w + gap;
        }
    }

private:
    std::vector<Segment> segments_;
    int selectedIndex_;
};

namespace {

QString colorForStepType(const QString& stepType, bool isRepeat) {
    if (isRepeat) {
        return "#2563eb";
    }
    if (stepType == "Warm-up") {
        return "#dc2626";
    }
    if (stepType == "Cooldown") {
        return "#16a34a";
    }
    if (stepType == "Herstel") {
        return "#64748b";
    }
    return "#007cc3";
}

QString formatDurationText(const WorkoutBuilderTab::GarminStep& st) {
    if (st.durationMode == WorkoutBuilderTab::DurationMode::LapButton) {
        return "Druk op de knop Lap";
    }
    if (st.durationMode == WorkoutBuilderTab::DurationMode::TimeMinutes) {
        const int totalSec = static_cast<int>(std::llround(st.durationValue * 60.0));
        const int mins = totalSec / 60;
        const int secs = totalSec % 60;
        return QString("%1:%2").arg(mins).arg(secs, 2, 10, QChar('0'));
    }
    return QString::number(st.durationValue, 'f', 2) + " km";
}

QString formatTargetText(const WorkoutBuilderTab::GarminStep& st) {
    if (st.targetMode == WorkoutBuilderTab::TargetMode::HeartRateZone) {
        return QString("Hartslagzone %1").arg(st.targetValue);
    }
    if (st.targetMode == WorkoutBuilderTab::TargetMode::PaceZone) {
        return QString("Tempozone %1").arg(st.targetValue);
    }
    return "Geen intensiteitsdoel";
}

double estimatedMinutesForStep(const WorkoutBuilderTab::GarminStep& st) {
    double baseMins = 6.0;
    if (st.durationMode == WorkoutBuilderTab::DurationMode::TimeMinutes) {
        baseMins = std::max(1.0, st.durationValue);
    } else if (st.durationMode == WorkoutBuilderTab::DurationMode::DistanceKm) {
        baseMins = std::max(1.0, st.durationValue * 5.0);
    } else {
        baseMins = (st.stepType == "Warm-up" || st.stepType == "Cooldown") ? 10.0 : 6.0;
    }
    return baseMins * static_cast<double>(std::max(1, st.repeatCount));
}

QComboBox* makeCleanCombo(const QStringList& items) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setCursor(Qt::PointingHandCursor);
    cb->setStyleSheet(
        "QComboBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 32px 6px 12px; font-size: 13px; }"
        "QComboBox:hover { border-color: #007cc3; }"
        "QComboBox::drop-down { border: none; width: 28px; background: transparent; }"
        "QComboBox::down-arrow { width: 0px; height: 0px; border-left: 5px solid transparent; "
        "border-right: 5px solid transparent; border-top: 6px solid #475569; margin-right: 10px; }");
    return cb;
}

template <typename SpinT>
void styleCleanSpinBox(SpinT* sb) {
    sb->setMinimumHeight(36);
    sb->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    sb->setStyleSheet(
        "QAbstractSpinBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 34px 6px 12px; font-size: 13px; }"
        "QAbstractSpinBox:hover { border-color: #007cc3; }"
        "QAbstractSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0; "
        "border-top-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::up-button:hover { background-color: #e0f2fe; }"
        "QAbstractSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; "
        "border-bottom-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::down-button:hover { background-color: #e0f2fe; }");
}

void clearLayout(QLayout* layout) {
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        } else if (QLayout* child = item->layout()) {
            clearLayout(child);
        }
        delete item;
    }
}

} // namespace

WorkoutBuilderTab::WorkoutBuilderTab(QWidget* parent)
    : QWidget(parent),
    workoutTitleEdit_(new QLineEdit("Hardloop-workout (2)")),
    cancelWorkoutBtn_(new QPushButton("Annuleer")),
    saveWorkoutBtn_(new QPushButton("Sla workout op")),
    statusBanner_(new QLabel),
    summaryLabel_(new QLabel),
    workoutBar_(new WorkoutBarWidget),
    mainModeStack_(new QStackedWidget),
    stepsListLayout_(new QVBoxLayout),
    stepEditorBox_(new QFrame),
    editingHeaderLabel_(new QLabel("Stap wordt bewerkt...")),
    editorStepType_(makeCleanCombo({"Warm-up", "Hardlopen", "Herstel", "Duurloop", "Cooldown"})),
    editorNotes_(new QLineEdit),
    editorDurationMode_(makeCleanCombo({"Druk op de knop Lap", "Tijd (minuten)", "Afstand (km)"})),
    editorDurationValue_(new QDoubleSpinBox),
    editorDurationValueLabel_(new QLabel("Waarde")),
    editorTargetMode_(makeCleanCombo({"Geen doel", "Hartslagzone", "Tempozone"})),
    editorTargetValue_(new QSpinBox),
    editorTargetValueLabel_(new QLabel("Zone")),
    editorOkBtn_(new QPushButton("OK")),
    addStepBtn_(new QPushButton("+ Voeg stap toe")),
    addRepeatBtn_(new QPushButton("+ Voeg herhaling toe")),
    reorderBtn_(new QPushButton("Wijzig volgorde")),
    workoutNotesEdit_(new QLineEdit),
    reorderListLayout_(new QVBoxLayout),
    reorderCancelBtn_(new QPushButton("Annuleer")),
    reorderOkBtn_(new QPushButton("OK")),
    selectedStepIndex_(0) {
    steps_ = {
        {"Warm-up", "", DurationMode::LapButton, 10.0, TargetMode::NoTarget, 1, 1, false, "#dc2626"},
        {"Hardlopen", "", DurationMode::DistanceKm, 1.0, TargetMode::NoTarget, 2, 1, false, "#007cc3"},
        {"Hardlopen", "Herhalingsblok", DurationMode::DistanceKm, 1.0, TargetMode::HeartRateZone, 4, 2, true, "#2563eb"},
        {"Cooldown", "", DurationMode::LapButton, 8.0, TargetMode::NoTarget, 1, 1, false, "#16a34a"}
    };
    savedSnapshot_ = steps_;

    const QString secondaryBtnStyle =
        "QPushButton { background-color: #f1f5f9; color: #0f172a; border: 1px solid #cbd5e1; "
        "padding: 8px 16px; border-radius: 6px; font-weight: 600; font-size: 13px; }"
        "QPushButton:hover { background-color: #e2e8f0; }";
    const QString primaryBtnStyle =
        "QPushButton { background-color: #007cc3; color: #ffffff; border: none; "
        "padding: 8px 18px; border-radius: 6px; font-weight: bold; font-size: 13px; }"
        "QPushButton:hover { background-color: #0066a1; }";

    cancelWorkoutBtn_->setStyleSheet(secondaryBtnStyle);
    saveWorkoutBtn_->setStyleSheet(primaryBtnStyle);
    cancelWorkoutBtn_->setCursor(Qt::PointingHandCursor);
    saveWorkoutBtn_->setCursor(Qt::PointingHandCursor);

    statusBanner_->hide();
    summaryLabel_->setStyleSheet("color: #475569; font-size: 12px; font-weight: 600;");

    workoutTitleEdit_->setStyleSheet(
        "QLineEdit { font-size: 21px; font-weight: bold; color: #0f172a; background: transparent; "
        "border: 1px solid transparent; padding: 4px 8px; }"
        "QLineEdit:hover, QLineEdit:focus { background: #ffffff; border: 1px solid #cbd5e1; border-radius: 6px; }");

    addStepBtn_->setStyleSheet(primaryBtnStyle + " QPushButton { text-align: left; }");
    addRepeatBtn_->setStyleSheet(primaryBtnStyle + " QPushButton { text-align: left; }");
    addStepBtn_->setCursor(Qt::PointingHandCursor);
    addRepeatBtn_->setCursor(Qt::PointingHandCursor);

    reorderBtn_->setCursor(Qt::PointingHandCursor);
    reorderBtn_->setStyleSheet(
        "QPushButton { background-color: #ffffff; color: #007cc3; border: 1px solid #bae6fd; "
        "padding: 8px 14px; border-radius: 6px; font-weight: 600; text-align: left; }"
        "QPushButton:hover { background-color: #e0f2fe; border-color: #007cc3; }");

    workoutNotesEdit_->setPlaceholderText("Voeg workoutnotities toe...");
    workoutNotesEdit_->setMinimumHeight(72);
    workoutNotesEdit_->setStyleSheet(
        "QLineEdit { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 8px 10px; }");

    // Uitgeklapte Garmin stap-editor
    stepEditorBox_->setStyleSheet(
        "QFrame { background-color: #ffffff; border: 2px solid #007cc3; border-radius: 8px; }");
    auto* editorLayout = new QVBoxLayout(stepEditorBox_);
    editorLayout->setContentsMargins(20, 16, 20, 18);
    editorLayout->setSpacing(14);

    editingHeaderLabel_->setStyleSheet("font-size: 12px; color: #007cc3; border: none; font-weight: 700;");
    editorLayout->addWidget(editingHeaderLabel_);

    auto* stapInfoTitle = new QLabel("Stapinfo");
    stapInfoTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #0f172a; border: none;");
    editorLayout->addWidget(stapInfoTitle);

    editorNotes_->setPlaceholderText("Voeg stapnotities toe");
    editorNotes_->setMinimumHeight(36);
    editorNotes_->setStyleSheet(
        "QLineEdit { border: 1px solid #cbd5e1; border-radius: 6px; padding: 6px 10px; background: #ffffff; color: #0f172a; }");

    auto* stapInfoRow = new QHBoxLayout;
    stapInfoRow->setSpacing(16);

    auto* leftStapInfo = new QVBoxLayout;
    leftStapInfo->setSpacing(6);
    auto* stapTypeLbl = new QLabel("Staptype");
    stapTypeLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    editorStepType_->setMaximumWidth(300);
    leftStapInfo->addWidget(stapTypeLbl);
    leftStapInfo->addWidget(editorStepType_);

    auto* rightStapInfo = new QVBoxLayout;
    rightStapInfo->setSpacing(6);
    auto* notesLbl = new QLabel("Opmerkingen");
    notesLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    rightStapInfo->addWidget(notesLbl);
    rightStapInfo->addWidget(editorNotes_);

    stapInfoRow->addLayout(leftStapInfo, 1);
    stapInfoRow->addLayout(rightStapInfo, 1);
    editorLayout->addLayout(stapInfoRow);

    auto* divider1 = new QFrame;
    divider1->setFrameShape(QFrame::HLine);
    divider1->setStyleSheet("background-color: #e2e8f0; max-height: 1px; border: none;");
    editorLayout->addWidget(divider1);

    auto* duurTitle = new QLabel("Duur");
    duurTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #0f172a; border: none;");
    editorLayout->addWidget(duurTitle);

    editorDurationValue_->setRange(0.25, 300.0);
    editorDurationValue_->setSingleStep(1.0);
    editorDurationValue_->setDecimals(2);
    editorDurationValue_->setValue(10.0);
    editorDurationValue_->setMaximumWidth(180);
    styleCleanSpinBox(editorDurationValue_);

    auto* duurRow = new QHBoxLayout;
    duurRow->setSpacing(16);
    auto* duurTypeCol = new QVBoxLayout;
    duurTypeCol->setSpacing(6);
    auto* duurTypeLbl = new QLabel("Type");
    duurTypeLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    editorDurationMode_->setMaximumWidth(280);
    duurTypeCol->addWidget(duurTypeLbl);
    duurTypeCol->addWidget(editorDurationMode_);

    auto* duurValCol = new QVBoxLayout;
    duurValCol->setSpacing(6);
    editorDurationValueLabel_->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    duurValCol->addWidget(editorDurationValueLabel_);
    duurValCol->addWidget(editorDurationValue_);

    duurRow->addLayout(duurTypeCol);
    duurRow->addLayout(duurValCol);
    duurRow->addStretch();
    editorLayout->addLayout(duurRow);

    auto* divider2 = new QFrame;
    divider2->setFrameShape(QFrame::HLine);
    divider2->setStyleSheet("background-color: #e2e8f0; max-height: 1px; border: none;");
    editorLayout->addWidget(divider2);

    auto* doelTitle = new QLabel("Intensiteitsdoel");
    doelTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #0f172a; border: none;");
    editorLayout->addWidget(doelTitle);

    editorTargetValue_->setRange(1, 5);
    editorTargetValue_->setValue(2);
    editorTargetValue_->setMaximumWidth(150);
    styleCleanSpinBox(editorTargetValue_);

    auto* doelRow = new QHBoxLayout;
    doelRow->setSpacing(16);
    auto* doelTypeCol = new QVBoxLayout;
    doelTypeCol->setSpacing(6);
    auto* doelTypeLbl = new QLabel("Type");
    doelTypeLbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    editorTargetMode_->setMaximumWidth(280);
    doelTypeCol->addWidget(doelTypeLbl);
    doelTypeCol->addWidget(editorTargetMode_);

    auto* doelValCol = new QVBoxLayout;
    doelValCol->setSpacing(6);
    editorTargetValueLabel_->setStyleSheet("font-size: 12px; font-weight: 600; color: #1e293b; border: none;");
    doelValCol->addWidget(editorTargetValueLabel_);
    doelValCol->addWidget(editorTargetValue_);

    doelRow->addLayout(doelTypeCol);
    doelRow->addLayout(doelValCol);
    doelRow->addStretch();
    editorLayout->addLayout(doelRow);

    editorOkBtn_->setStyleSheet(primaryBtnStyle);
    editorOkBtn_->setCursor(Qt::PointingHandCursor);
    auto* okRow = new QHBoxLayout;
    okRow->addStretch();
    okRow->addWidget(editorOkBtn_);
    editorLayout->addLayout(okRow);

    // Page 0: Workout-builder + rechteracties
    auto* builderPage = new QWidget;
    auto* builderSplit = new QHBoxLayout(builderPage);
    builderSplit->setContentsMargins(0, 0, 0, 0);
    builderSplit->setSpacing(22);

    auto* leftCol = new QVBoxLayout;
    leftCol->setSpacing(12);
    leftCol->addWidget(workoutBar_);
    stepsListLayout_->setSpacing(10);
    leftCol->addLayout(stepsListLayout_);
    leftCol->addStretch();

    auto* rightPanel = new QFrame;
    rightPanel->setMaximumWidth(270);
    rightPanel->setMinimumWidth(235);
    rightPanel->setStyleSheet(
        "QFrame { background-color: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; }");
    auto* rightCol = new QVBoxLayout(rightPanel);
    rightCol->setContentsMargins(14, 14, 14, 14);
    rightCol->setSpacing(10);
    rightCol->addWidget(addStepBtn_);
    rightCol->addWidget(addRepeatBtn_);
    rightCol->addWidget(reorderBtn_);

    auto* rightNotesLbl = new QLabel("Opmerkingen");
    rightNotesLbl->setStyleSheet("font-size: 12px; font-weight: 700; color: #1e293b; border: none; margin-top: 6px;");
    rightCol->addWidget(rightNotesLbl);
    rightCol->addWidget(workoutNotesEdit_);

    auto* garminHint = new QLabel("Klik op een stapkaart om deze open te klappen, of gebruik 'Wijzig volgorde' om stappen te verplaatsen.");
    garminHint->setWordWrap(true);
    garminHint->setStyleSheet("color: #64748b; font-size: 11px; border: none;");
    rightCol->addWidget(garminHint);
    rightCol->addStretch();

    builderSplit->addLayout(leftCol, 3);
    builderSplit->addWidget(rightPanel, 1);

    // Page 1: Workoutvolgorde wijzigen
    auto* reorderPage = new QWidget;
    auto* reorderMain = new QVBoxLayout(reorderPage);
    reorderMain->setContentsMargins(0, 0, 0, 0);
    reorderMain->setSpacing(14);

    auto* reorderTop = new QHBoxLayout;
    auto* reorderTitle = new QLabel("Workoutvolgorde wijzigen");
    reorderTitle->setStyleSheet("font-size: 19px; font-weight: bold; color: #0f172a;");
    reorderCancelBtn_->setStyleSheet(secondaryBtnStyle);
    reorderOkBtn_->setStyleSheet(primaryBtnStyle);
    reorderCancelBtn_->setCursor(Qt::PointingHandCursor);
    reorderOkBtn_->setCursor(Qt::PointingHandCursor);

    reorderTop->addWidget(reorderTitle);
    reorderTop->addStretch();
    reorderTop->addWidget(reorderCancelBtn_);
    reorderTop->addWidget(reorderOkBtn_);

    auto* reorderDivider = new QFrame;
    reorderDivider->setFrameShape(QFrame::HLine);
    reorderDivider->setStyleSheet("background-color: #cbd5e1; max-height: 1px;");

    reorderListLayout_->setSpacing(10);
    reorderMain->addLayout(reorderTop);
    reorderMain->addWidget(reorderDivider);
    reorderMain->addLayout(reorderListLayout_);
    reorderMain->addStretch();

    mainModeStack_->addWidget(builderPage);
    mainModeStack_->addWidget(reorderPage);

    // Bovenste header-kaart
    auto* mainCard = new QFrame;
    mainCard->setProperty("class", "card");
    auto* cardLayout = new QVBoxLayout(mainCard);
    cardLayout->setContentsMargins(20, 18, 20, 20);
    cardLayout->setSpacing(14);

    auto* headerRow = new QHBoxLayout;
    headerRow->setSpacing(12);
    auto* badgeIcon = new QLabel("🏃");
    badgeIcon->setFixedSize(40, 40);
    badgeIcon->setAlignment(Qt::AlignCenter);
    badgeIcon->setStyleSheet("background-color: #007cc3; color: #ffffff; font-size: 18px; border-radius: 20px;");

    auto* titleCol = new QVBoxLayout;
    titleCol->setSpacing(2);
    titleCol->addWidget(workoutTitleEdit_);
    titleCol->addWidget(summaryLabel_);

    headerRow->addWidget(badgeIcon);
    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(cancelWorkoutBtn_);
    headerRow->addWidget(saveWorkoutBtn_);

    cardLayout->addLayout(headerRow);
    cardLayout->addWidget(statusBanner_);
    cardLayout->addWidget(mainModeStack_);

    auto* scrollContent = new QWidget;
    auto* scrollLayout = new QVBoxLayout(scrollContent);
    scrollLayout->setContentsMargins(20, 18, 20, 24);
    scrollLayout->addWidget(mainCard);
    scrollLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContent);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(scrollArea);

    connect(cancelWorkoutBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::cancelWorkoutEdits);
    connect(saveWorkoutBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::saveWorkout);
    connect(addStepBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::addNewStep);
    connect(addRepeatBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::addRepeatGroup);
    connect(reorderBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::enterReorderMode);
    connect(reorderCancelBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::cancelReorderMode);
    connect(reorderOkBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::confirmReorderMode);
    connect(editorOkBtn_, &QPushButton::clicked, this, &WorkoutBuilderTab::applyStepEditorOk);

    connect(editorDurationMode_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int idx) {
        editorDurationValue_->setVisible(idx != 0);
        editorDurationValueLabel_->setVisible(idx != 0);
        editorDurationValueLabel_->setText(idx == 1 ? "Duur (minuten)" : "Afstand (km)");
    });
    connect(editorTargetMode_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int idx) {
        editorTargetValue_->setVisible(idx != 0);
        editorTargetValueLabel_->setVisible(idx != 0);
    });

    rebuildStepCards();
    updateWorkoutBar();
}

void WorkoutBuilderTab::selectStep(int index) {
    if (steps_.empty()) {
        return;
    }
    selectedStepIndex_ = std::clamp(index, 0, static_cast<int>(steps_.size()) - 1);
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
}

void WorkoutBuilderTab::populateEditorFromStep(int index) {
    if (index < 0 || index >= static_cast<int>(steps_.size())) {
        return;
    }
    const auto& st = steps_[index];
    editingHeaderLabel_->setText(QString("Stap %1 wordt bewerkt...").arg(index + 1));

    const int typeIdx = editorStepType_->findText(st.stepType);
    editorStepType_->setCurrentIndex(typeIdx >= 0 ? typeIdx : 1);
    editorNotes_->setText(st.notes);

    const int dMode = static_cast<int>(st.durationMode);
    editorDurationMode_->setCurrentIndex(dMode);
    editorDurationValue_->setValue(st.durationValue);
    editorDurationValue_->setVisible(dMode != 0);
    editorDurationValueLabel_->setVisible(dMode != 0);
    editorDurationValueLabel_->setText(dMode == 1 ? "Duur (minuten)" : "Afstand (km)");

    const int tMode = static_cast<int>(st.targetMode);
    editorTargetMode_->setCurrentIndex(tMode);
    editorTargetValue_->setValue(st.targetValue);
    editorTargetValue_->setVisible(tMode != 0);
    editorTargetValueLabel_->setVisible(tMode != 0);
}

void WorkoutBuilderTab::applyStepEditorOk() {
    if (selectedStepIndex_ < 0 || selectedStepIndex_ >= static_cast<int>(steps_.size())) {
        return;
    }
    auto& st = steps_[selectedStepIndex_];
    st.stepType = editorStepType_->currentText();
    st.notes = editorNotes_->text().trimmed();
    st.durationMode = static_cast<DurationMode>(editorDurationMode_->currentIndex());
    st.durationValue = editorDurationValue_->value();
    st.targetMode = static_cast<TargetMode>(editorTargetMode_->currentIndex());
    st.targetValue = editorTargetValue_->value();
    st.colorHex = colorForStepType(st.stepType, st.isRepeatGroup);

    rebuildStepCards();
    updateWorkoutBar();
    showBannerStatus("Stap opgeslagen.", "#e0f2fe", "#0369a1");
}

void WorkoutBuilderTab::addNewStep() {
    steps_.push_back({"Hardlopen", "", DurationMode::DistanceKm, 1.0, TargetMode::NoTarget, 2, 1, false, "#007cc3"});
    selectedStepIndex_ = static_cast<int>(steps_.size()) - 1;
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
}

void WorkoutBuilderTab::addRepeatGroup() {
    steps_.push_back({"Hardlopen", "Herhalingsblok", DurationMode::DistanceKm, 1.0, TargetMode::HeartRateZone, 4, 2, true, "#2563eb"});
    selectedStepIndex_ = static_cast<int>(steps_.size()) - 1;
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
}

void WorkoutBuilderTab::enterReorderMode() {
    reorderDraft_ = steps_;
    refreshReorderRows();
    mainModeStack_->setCurrentIndex(1);
}

void WorkoutBuilderTab::refreshReorderRows() {
    clearLayout(reorderListLayout_);

    for (size_t i = 0; i < reorderDraft_.size(); ++i) {
        const auto& st = reorderDraft_[i];
        const int idx = static_cast<int>(i);

        auto* rowCard = new QFrame;
        rowCard->setStyleSheet(
            QString("QFrame { background-color: #ffffff; border: 1px solid #cbd5e1; "
                    "border-left: 5px solid %1; border-radius: 8px; }")
                .arg(st.colorHex));

        auto* hl = new QHBoxLayout(rowCard);
        hl->setContentsMargins(14, 10, 14, 10);
        hl->setSpacing(12);

        auto* numBadge = new QLabel(QString::number(idx + 1));
        numBadge->setFixedSize(28, 28);
        numBadge->setAlignment(Qt::AlignCenter);
        numBadge->setStyleSheet(
            "background-color: #f1f5f9; color: #0f172a; font-weight: bold; "
            "border-radius: 14px; border: 1px solid #cbd5e1;");

        const QString title = st.isRepeatGroup
                                  ? QString("Herhaal %1 keer — %2").arg(st.repeatCount).arg(st.stepType)
                                  : st.stepType;
        const QString sub = st.notes.isEmpty()
                                ? formatDurationText(st)
                                : QString("%1 • %2").arg(formatDurationText(st), st.notes);

        auto* info = new QLabel(
            QString("<span style='font-size:14px;font-weight:700;color:#0f172a;'>%1</span>"
                    "<br><span style='font-size:12px;color:#475569;'>%2</span>")
                .arg(title.toHtmlEscaped(), sub.toHtmlEscaped()));
        info->setStyleSheet("border: none;");

        auto* upBtn = new QPushButton("Omhoog");
        auto* downBtn = new QPushButton("Omlaag");
        upBtn->setMinimumHeight(34);
        downBtn->setMinimumHeight(34);
        upBtn->setMinimumWidth(84);
        downBtn->setMinimumWidth(84);
        upBtn->setCursor(Qt::PointingHandCursor);
        downBtn->setCursor(Qt::PointingHandCursor);

        const QString moveBtnStyle =
            "QPushButton { background-color: #f8fafc; color: #0f172a; border: 1px solid #cbd5e1; "
            "border-radius: 6px; font-weight: 600; padding: 6px 12px; }"
            "QPushButton:hover { background-color: #e0f2fe; border-color: #007cc3; color: #0369a1; }"
            "QPushButton:disabled { background-color: #f8fafc; color: #cbd5e1; border-color: #e2e8f0; }";

        upBtn->setStyleSheet(moveBtnStyle);
        downBtn->setStyleSheet(moveBtnStyle);
        upBtn->setEnabled(idx > 0);
        downBtn->setEnabled(idx + 1 < static_cast<int>(reorderDraft_.size()));

        connect(upBtn, &QPushButton::clicked, this, [this, idx]() {
            if (idx > 0) {
                std::swap(reorderDraft_[idx], reorderDraft_[idx - 1]);
                refreshReorderRows();
            }
        });

        connect(downBtn, &QPushButton::clicked, this, [this, idx]() {
            if (idx + 1 < static_cast<int>(reorderDraft_.size())) {
                std::swap(reorderDraft_[idx], reorderDraft_[idx + 1]);
                refreshReorderRows();
            }
        });

        hl->addWidget(numBadge);
        hl->addWidget(info, 1);
        hl->addWidget(upBtn);
        hl->addWidget(downBtn);
        reorderListLayout_->addWidget(rowCard);
    }
}

void WorkoutBuilderTab::cancelReorderMode() {
    reorderDraft_.clear();
    mainModeStack_->setCurrentIndex(0);
}

void WorkoutBuilderTab::confirmReorderMode() {
    steps_ = reorderDraft_;
    reorderDraft_.clear();
    selectedStepIndex_ = 0;
    mainModeStack_->setCurrentIndex(0);
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
    showBannerStatus("Workoutvolgorde bijgewerkt.", "#e0f2fe", "#0369a1");
}

void WorkoutBuilderTab::saveWorkout() {
    savedSnapshot_ = steps_;
    showBannerStatus(
        QString("Workout \"%1\" opgeslagen (%2 stappen).")
            .arg(workoutTitleEdit_->text().trimmed().isEmpty() ? "Hardloop-workout" : workoutTitleEdit_->text().trimmed())
            .arg(steps_.size()),
        "#dcfce7",
        "#166534");
}

void WorkoutBuilderTab::cancelWorkoutEdits() {
    steps_ = savedSnapshot_;
    selectedStepIndex_ = 0;
    mainModeStack_->setCurrentIndex(0);
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
    showBannerStatus("Wijzigingen geannuleerd; opgeslagen workout hersteld.", "#f1f5f9", "#334155");
}

void WorkoutBuilderTab::rebuildStepCards() {
    if (stepEditorBox_->parentWidget()) {
        stepEditorBox_->setParent(nullptr);
    }
    clearLayout(stepsListLayout_);

    for (size_t i = 0; i < steps_.size(); ++i) {
        const auto& st = steps_[i];
        const int idx = static_cast<int>(i);

        if (idx == selectedStepIndex_) {
            populateEditorFromStep(idx);
            stepsListLayout_->addWidget(stepEditorBox_);
            continue;
        }

        auto* card = new QFrame;
        card->setCursor(Qt::PointingHandCursor);
        card->setStyleSheet(
            QString("QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-left: 5px solid %1; border-radius: 8px; }"
                    "QFrame:hover { border-color: #94a3b8; border-left-width: 5px; border-left-color: %1; }")
                .arg(st.colorHex));

        auto* outer = new QVBoxLayout(card);
        outer->setContentsMargins(16, 12, 16, 12);
        outer->setSpacing(6);

        auto* topRow = new QHBoxLayout;
        auto* titleLbl = new QLabel(st.isRepeatGroup ? QString("Herhaal %1 keer").arg(st.repeatCount) : st.stepType);
        titleLbl->setStyleSheet("font-size: 14px; font-weight: 700; color: #0f172a; border: none;");

        auto* delBtn = new QPushButton("Verwijder");
        delBtn->setEnabled(steps_.size() > 1);
        delBtn->setCursor(Qt::PointingHandCursor);
        delBtn->setStyleSheet(
            "QPushButton { background-color: #fef2f2; color: #b91c1c; border: 1px solid #fecaca; "
            "border-radius: 5px; padding: 4px 10px; font-size: 12px; font-weight: 600; }"
            "QPushButton:hover { background-color: #fee2e2; }"
            "QPushButton:disabled { background-color: #f8fafc; color: #cbd5e1; border-color: #e2e8f0; }");

        connect(delBtn, &QPushButton::clicked, this, [this, idx]() {
            if (steps_.size() <= 1 || idx < 0 || idx >= static_cast<int>(steps_.size())) {
                return;
            }
            steps_.erase(steps_.begin() + idx);
            selectedStepIndex_ = std::clamp(selectedStepIndex_, 0, static_cast<int>(steps_.size()) - 1);
            rebuildStepCards();
            populateEditorFromStep(selectedStepIndex_);
            updateWorkoutBar();
        });

        topRow->addWidget(titleLbl);
        topRow->addStretch();
        topRow->addWidget(delBtn);
        outer->addLayout(topRow);

        if (st.isRepeatGroup) {
            auto* inner = new QFrame;
            inner->setStyleSheet(
                "QFrame { background-color: #f8fafc; border: 1px solid #e2e8f0; border-left: 3px solid #007cc3; border-radius: 6px; }");
            auto* il = new QVBoxLayout(inner);
            il->setContentsMargins(12, 8, 12, 8);
            auto* subTitle = new QLabel(st.stepType);
            subTitle->setStyleSheet("font-weight: 600; color: #0f172a; border: none;");
            auto* subDur = new QLabel(QString("%1 • %2").arg(formatDurationText(st), formatTargetText(st)));
            subDur->setStyleSheet("color: #475569; font-size: 12px; border: none;");
            il->addWidget(subTitle);
            il->addWidget(subDur);
            outer->addWidget(inner);
        } else {
            auto* durLbl = new QLabel(QString("%1 • %2").arg(formatDurationText(st), formatTargetText(st)));
            durLbl->setStyleSheet("color: #475569; font-size: 12px; font-weight: 600; border: none;");
            outer->addWidget(durLbl);
        }

        card->installEventFilter(this);
        card->setProperty("stepIndex", idx);
        stepsListLayout_->addWidget(card);
    }
}

bool WorkoutBuilderTab::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        const QVariant prop = watched->property("stepIndex");
        if (prop.isValid()) {
            selectStep(prop.toInt());
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void WorkoutBuilderTab::updateWorkoutBar() {
    std::vector<WorkoutBarWidget::Segment> segs;
    double totalMins = 0.0;
    for (size_t i = 0; i < steps_.size(); ++i) {
        const auto& st = steps_[i];
        const double mins = estimatedMinutesForStep(st);
        totalMins += mins;
        segs.push_back({st.stepType, mins, QColor(st.colorHex), static_cast<int>(i)});
    }
    workoutBar_->setSegments(segs, selectedStepIndex_);
    summaryLabel_->setText(
        QString("%1 stappen • Geschatte totale duur: ~%2 min")
            .arg(steps_.size())
            .arg(qRound(totalMins)));
}

void WorkoutBuilderTab::showBannerStatus(const QString& text, const QString& bgHex, const QString& fgHex) {
    statusBanner_->setText(text);
    statusBanner_->setStyleSheet(
        QString("background-color: %1; color: %2; padding: 9px 14px; border-radius: 6px; font-size: 12px; font-weight: 600;")
            .arg(bgHex, fgHex));
    statusBanner_->show();
}

} // namespace endurancehub