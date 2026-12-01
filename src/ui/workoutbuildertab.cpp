#include "ui/WorkoutBuilderTab.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <vector>

#include "ui/GarminUiHelper.h"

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
    if (isRepeat) return "#2563eb";
    if (stepType == "Warm-up") return "#dc2626";
    if (stepType == "Cooldown") return "#16a34a";
    if (stepType == "Herstel") return "#64748b";
    return "#007cc3";
}

QString formatDurationText(const WorkoutBuilderTab::GarminStep& st) {
    if (st.durationMode == WorkoutBuilderTab::DurationMode::LapButton) {
        return "Druk op de knop Lap";
    }
    if (st.durationMode == WorkoutBuilderTab::DurationMode::TimeMinutes) {
        const int totalSec = static_cast<int>(std::llround(st.durationValue * 60.0));
        return QString("%1:%2").arg(totalSec / 60).arg(totalSec % 60, 2, 10, QChar('0'));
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
    cancelWorkoutBtn_(GarminUiHelper::makeSecondaryButton("Annuleer")),
    saveWorkoutBtn_(GarminUiHelper::makeSecondaryButton("Sla workout op")),
    statusBanner_(new QLabel),
    summaryLabel_(new QLabel),
    workoutBar_(new WorkoutBarWidget),
    mainModeStack_(new QStackedWidget),
    stepsListLayout_(new QVBoxLayout),
    stepEditorBox_(new QFrame),
    editingHeaderLabel_(GarminUiHelper::makeSectionLabel("Stap wordt bewerkt...")),
    editorStepType_(GarminUiHelper::makeComboBox(
        {"Warm-up", "Hardlopen", "Herstel", "Duurloop", "Cooldown"}, 240)),
    editorNotes_(new QLineEdit),
    editorDurationMode_(GarminUiHelper::makeComboBox(
        {"Druk op de knop Lap", "Tijd (minuten)", "Afstand (km)"}, 240)),
    editorDurationValue_(GarminUiHelper::makeDoubleSpinBox(0.25, 300.0, 10.0, 2, 1.0, "", 160)),
    editorDurationValueLabel_(GarminUiHelper::makeSectionLabel("Waarde")),
    editorTargetMode_(GarminUiHelper::makeComboBox(
        {"Geen doel", "Hartslagzone", "Tempozone"}, 240)),
    editorTargetValue_(GarminUiHelper::makeSpinBox(1, 5, 2, "", 140)),
    editorTargetValueLabel_(GarminUiHelper::makeSectionLabel("Zone")),
    editorOkBtn_(GarminUiHelper::makeSecondaryButton("OK")),
    addStepBtn_(GarminUiHelper::makeSecondaryButton("+ Voeg stap toe")),
    addRepeatBtn_(GarminUiHelper::makeSecondaryButton("+ Voeg herhaling toe")),
    reorderBtn_(GarminUiHelper::makeSecondaryButton("Wijzig volgorde")),
    workoutNotesEdit_(new QLineEdit),
    reorderListLayout_(new QVBoxLayout),
    reorderCancelBtn_(GarminUiHelper::makeSecondaryButton("Annuleer")),
    reorderOkBtn_(GarminUiHelper::makeSecondaryButton("OK")),
    selectedStepIndex_(0) {
    steps_ = {
        {"Warm-up", "", DurationMode::LapButton, 10.0, TargetMode::NoTarget, 1, 1, false, "#dc2626"},
        {"Hardlopen", "", DurationMode::DistanceKm, 1.0, TargetMode::NoTarget, 2, 1, false, "#007cc3"},
        {"Hardlopen", "Herhalingsblok", DurationMode::DistanceKm, 1.0, TargetMode::HeartRateZone, 4, 2, true, "#2563eb"},
        {"Cooldown", "", DurationMode::LapButton, 8.0, TargetMode::NoTarget, 1, 1, false, "#16a34a"}
    };
    savedSnapshot_ = steps_;

    statusBanner_->hide();
    summaryLabel_->setProperty("mutedText", true);
    workoutNotesEdit_->setPlaceholderText("Voeg workoutnotities toe...");
    workoutNotesEdit_->setMinimumHeight(72);
    editorNotes_->setPlaceholderText("Voeg stapnotities toe");

    // Stap-editor opbouw
    auto* editorLayout = new QVBoxLayout(stepEditorBox_);
    editorLayout->setContentsMargins(16, 14, 16, 16);
    editorLayout->setSpacing(12);
    editorLayout->addWidget(editingHeaderLabel_);
    editorLayout->addWidget(GarminUiHelper::makeSectionLabel("Stapinfo"));

    auto* stapInfoRow = new QHBoxLayout;
    stapInfoRow->setSpacing(14);
    auto* leftStapInfo = new QVBoxLayout;
    leftStapInfo->addWidget(GarminUiHelper::makeSectionLabel("Staptype"));
    leftStapInfo->addWidget(editorStepType_);
    auto* rightStapInfo = new QVBoxLayout;
    rightStapInfo->addWidget(GarminUiHelper::makeSectionLabel("Opmerkingen"));
    rightStapInfo->addWidget(editorNotes_);
    stapInfoRow->addLayout(leftStapInfo, 1);
    stapInfoRow->addLayout(rightStapInfo, 1);
    editorLayout->addLayout(stapInfoRow);

    editorLayout->addWidget(GarminUiHelper::makeSectionLabel("Duur"));
    auto* duurRow = new QHBoxLayout;
    duurRow->setSpacing(14);
    auto* duurTypeCol = new QVBoxLayout;
    duurTypeCol->addWidget(GarminUiHelper::makeSectionLabel("Type"));
    duurTypeCol->addWidget(editorDurationMode_);
    auto* duurValCol = new QVBoxLayout;
    duurValCol->addWidget(editorDurationValueLabel_);
    duurValCol->addWidget(editorDurationValue_);
    duurRow->addLayout(duurTypeCol);
    duurRow->addLayout(duurValCol);
    duurRow->addStretch();
    editorLayout->addLayout(duurRow);

    editorLayout->addWidget(GarminUiHelper::makeSectionLabel("Intensiteitsdoel"));
    auto* doelRow = new QHBoxLayout;
    doelRow->setSpacing(14);
    auto* doelTypeCol = new QVBoxLayout;
    doelTypeCol->addWidget(GarminUiHelper::makeSectionLabel("Type"));
    doelTypeCol->addWidget(editorTargetMode_);
    auto* doelValCol = new QVBoxLayout;
    doelValCol->addWidget(editorTargetValueLabel_);
    doelValCol->addWidget(editorTargetValue_);
    doelRow->addLayout(doelTypeCol);
    doelRow->addLayout(doelValCol);
    doelRow->addStretch();
    editorLayout->addLayout(doelRow);

    auto* okRow = new QHBoxLayout;
    okRow->addStretch();
    okRow->addWidget(editorOkBtn_);
    editorLayout->addLayout(okRow);

    // Page 0: Workout-builder + acties
    auto* builderPage = new QWidget;
    auto* builderSplit = new QHBoxLayout(builderPage);
    builderSplit->setContentsMargins(0, 0, 0, 0);
    builderSplit->setSpacing(18);

    auto* leftCol = new QVBoxLayout;
    leftCol->setSpacing(10);
    leftCol->addWidget(workoutBar_);
    stepsListLayout_->setSpacing(10);
    leftCol->addLayout(stepsListLayout_);
    leftCol->addStretch();

    auto* rightLay = new QVBoxLayout;
    rightLay->setSpacing(10);
    rightLay->addWidget(addStepBtn_);
    rightLay->addWidget(addRepeatBtn_);
    rightLay->addWidget(reorderBtn_);
    rightLay->addWidget(GarminUiHelper::makeSectionLabel("Opmerkingen"));
    rightLay->addWidget(workoutNotesEdit_);
    auto* garminHint = new QLabel(
        "Klik op een stapkaart om deze open te klappen, of gebruik 'Wijzig volgorde'.");
    garminHint->setWordWrap(true);
    garminHint->setProperty("mutedText", true);
    rightLay->addWidget(garminHint);
    QFrame* rightPanel = GarminUiHelper::makeCard("Acties", rightLay);
    rightPanel->setMaximumWidth(270);
    rightPanel->setMinimumWidth(230);

    builderSplit->addLayout(leftCol, 3);
    builderSplit->addWidget(rightPanel, 1);

    // Page 1: Workoutvolgorde wijzigen
    auto* reorderPage = new QWidget;
    auto* reorderMain = new QVBoxLayout(reorderPage);
    reorderMain->setContentsMargins(0, 0, 0, 0);
    reorderMain->setSpacing(12);

    auto* reorderTop = new QHBoxLayout;
    reorderTop->addWidget(GarminUiHelper::makeSectionLabel("Workoutvolgorde wijzigen"));
    reorderTop->addStretch();
    reorderTop->addWidget(reorderCancelBtn_);
    reorderTop->addWidget(reorderOkBtn_);

    reorderListLayout_->setSpacing(10);
    reorderMain->addLayout(reorderTop);
    reorderMain->addLayout(reorderListLayout_);
    reorderMain->addStretch();

    mainModeStack_->addWidget(builderPage);
    mainModeStack_->addWidget(reorderPage);

    auto* cardLayout = new QVBoxLayout;
    cardLayout->setSpacing(12);
    auto* headerRow = new QHBoxLayout;
    headerRow->setSpacing(12);
    auto* titleCol = new QVBoxLayout;
    titleCol->setSpacing(2);
    titleCol->addWidget(workoutTitleEdit_);
    titleCol->addWidget(summaryLabel_);
    headerRow->addLayout(titleCol, 1);
    headerRow->addWidget(cancelWorkoutBtn_);
    headerRow->addWidget(saveWorkoutBtn_);

    cardLayout->addLayout(headerRow);
    cardLayout->addWidget(statusBanner_);
    cardLayout->addWidget(mainModeStack_);
    QFrame* mainCard = GarminUiHelper::makeCard("Workout builder", cardLayout);

    auto* mainLay = new QVBoxLayout;
    mainLay->setContentsMargins(18, 18, 18, 22);
    mainLay->addWidget(mainCard);
    mainLay->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLay);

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
    if (steps_.empty()) return;
    selectedStepIndex_ = std::clamp(index, 0, static_cast<int>(steps_.size()) - 1);
    rebuildStepCards();
    populateEditorFromStep(selectedStepIndex_);
    updateWorkoutBar();
}

void WorkoutBuilderTab::populateEditorFromStep(int index) {
    if (index < 0 || index >= static_cast<int>(steps_.size())) return;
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
    if (selectedStepIndex_ < 0 || selectedStepIndex_ >= static_cast<int>(steps_.size())) return;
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

        auto* rowLay = new QHBoxLayout;
        rowLay->setSpacing(10);

        const QString title = st.isRepeatGroup
                                  ? QString("Herhaal %1 keer — %2").arg(st.repeatCount).arg(st.stepType)
                                  : st.stepType;
        const QString sub = st.notes.isEmpty()
                                ? formatDurationText(st)
                                : QString("%1 • %2").arg(formatDurationText(st), st.notes);

        auto* numBadge = GarminUiHelper::makeBadge(QString::number(idx + 1), GarminUiHelper::BadgeTone::Neutral);
        auto* info = new QLabel(
            QString("<b>%1</b><br><span style='color:#475569;'>%2</span>")
                .arg(title.toHtmlEscaped(), sub.toHtmlEscaped()));

        auto* upBtn = GarminUiHelper::makeSecondaryButton("Omhoog");
        auto* downBtn = GarminUiHelper::makeSecondaryButton("Omlaag");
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

        rowLay->addWidget(numBadge);
        rowLay->addWidget(info, 1);
        rowLay->addWidget(upBtn);
        rowLay->addWidget(downBtn);
        reorderListLayout_->addLayout(rowLay);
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

        auto* outer = new QVBoxLayout;
        outer->setSpacing(6);

        auto* topRow = new QHBoxLayout;
        auto* titleLbl = GarminUiHelper::makeSectionLabel(
            st.isRepeatGroup ? QString("Herhaal %1 keer").arg(st.repeatCount) : st.stepType);
        auto* delBtn = GarminUiHelper::makeSecondaryButton("Verwijder");
        delBtn->setEnabled(steps_.size() > 1);

        connect(delBtn, &QPushButton::clicked, this, [this, idx]() {
            if (steps_.size() <= 1 || idx < 0 || idx >= static_cast<int>(steps_.size())) return;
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

        auto* durLbl = new QLabel(QString("%1 • %2").arg(formatDurationText(st), formatTargetText(st)));
        durLbl->setProperty("mutedText", true);
        outer->addWidget(durLbl);

        QFrame* card = GarminUiHelper::makeCard(st.stepType, outer);
        card->setCursor(Qt::PointingHandCursor);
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

void WorkoutBuilderTab::showBannerStatus(const QString& text, const QString& /*bgHex*/, const QString& /*fgHex*/) {
    statusBanner_->setText(text);
    statusBanner_->setProperty("mutedText", true);
    statusBanner_->show();
}

} // namespace endurancehub