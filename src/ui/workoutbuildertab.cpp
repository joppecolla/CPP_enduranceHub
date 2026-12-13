#include "ui/WorkoutBuilderTab.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "ui/GarminUiHelper.h"
#include "ui/workoutprofilewidget.h"

namespace endurancehub {

namespace {

// Standaard drempeltempo, gelijk aan de startwaarde (4:30 /km) in de Zones-tab.
constexpr double kDefaultThresholdSecPerKm = 270.0;

QLabel* makeLabel(const QString& text, const char* property) {
    auto* label = new QLabel(text);
    label->setProperty(property, true);
    return label;
}

QString stripeName(StepKind kind) {
    switch (kind) {
        case StepKind::Warmup: return "warmup";
        case StepKind::Recovery: return "recovery";
        case StepKind::Rest: return "rest";
        case StepKind::Cooldown: return "cooldown";
        case StepKind::Run:
        default: return "run";
    }
}

// 6.5 -> "6:30", 75 -> "1:15:00"
QString formatMinutes(double minutes) {
    const int totalSec = static_cast<int>(std::lround(minutes * 60.0));
    const int h = totalSec / 3600;
    const int m = (totalSec % 3600) / 60;
    const int s = totalSec % 60;
    if (h > 0) return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}

QString durationText(const PlanStep& step) {
    switch (step.durationKind) {
        case DurationKind::Time: return formatMinutes(step.durationValue);
        case DurationKind::Distance: return QString::number(step.durationValue, 'f', 2) + " km";
        case DurationKind::LapButton:
        default: return "Druk op de knop Lap";
    }
}

QString shortStepText(const PlanStep& step) {
    return QString("%1 %2").arg(WorkoutPlan::kindLabel(step.kind), durationText(step));
}

// Een waarde met een klein bijschrift eronder, zoals "1.00 km / Totale afstand".
QWidget* makeValueColumn(const QString& value, const QString& caption) {
    auto* col = new QWidget;
    auto* lay = new QVBoxLayout(col);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(2);
    lay->addWidget(makeLabel(value, "stepValue"));
    lay->addWidget(makeLabel(caption, "stepCaption"));
    return col;
}

// Vereiste 42: dynamic memory removing (delete or kill children)
// Bij het herbouwen van de stappen ruimen we de oude kaarten op: deleteLater() verwijdert de widget
// (en al zijn children) veilig zodra Qt klaar is, en delete item ruimt het layout-item zelf op.
void clearLayout(QLayout* layout) {
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide(); // meteen onzichtbaar, verwijderen gebeurt zodra Qt terug in de event loop is
            w->deleteLater();
        } else if (QLayout* child = item->layout()) {
            clearLayout(child);
        }
        delete item;
    }
}

void repolish(QWidget* widget) {
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

QPixmap stripeIcon(StepKind kind) {
    QPixmap pix(6, 28);
    pix.fill(WorkoutProfileWidget::colorFor(kind));
    return pix;
}

} // namespace

WorkoutBuilderTab::WorkoutBuilderTab(QWidget* parent)
    : QWidget(parent),
      zones_(kDefaultThresholdSecPerKm),
      pages_(new QStackedWidget) {
    pages_->addWidget(buildListPage());
    pages_->addWidget(buildEditorPage());
    pages_->addWidget(buildReorderPage());

    auto* mainLay = new QVBoxLayout;
    mainLay->setContentsMargins(28, 22, 28, 28);
    mainLay->addWidget(pages_);
    GarminUiHelper::setupScrollableTab(this, mainLay);

    loadWorkouts();
    showWorkoutList();
}

// ---------- Opslag (issue #2) ----------

// Vereiste 48: useful exception handling
// WorkoutStorage gooit een WorkoutStorageException als data/workouts.txt niet te openen is.
// We vangen die hier op en tonen een foutmelding in de lijst, in plaats van dat de app crasht.
void WorkoutBuilderTab::loadWorkouts() {
    try {
        workouts_ = storage_.load();
        sortWorkouts();
    } catch (const WorkoutStorageException& e) {
        workouts_.clear();
        showStatus(listStatusLabel_, QString::fromStdString(e.what()), true);
    }
}

bool WorkoutBuilderTab::persistWorkouts() {
    try {
        storage_.save(workouts_);
        return true;
    } catch (const WorkoutStorageException& e) {
        showStatus(listStatusLabel_, QString::fromStdString(e.what()), true);
        return false;
    }
}

// Vereiste 45: useful container class
// workouts_ is een std::vector<WorkoutPlan>: we sorteren hem op datum, voegen een kopie in bij
// dupliceren (insert) en verwijderen met erase. De tabel "Mijn workouts" toont rechtstreeks deze vector.
void WorkoutBuilderTab::sortWorkouts() {

    // Vereiste 49: useful usage of a lambda function
    // De lambda vergelijkt twee workouts op datum (nieuwste eerst); voor deze ene sortering
    // is een aparte benoemde functie overbodig.

    // Nieuwste datum bovenaan, zoals in Garmin Connect
    std::stable_sort(workouts_.begin(), workouts_.end(),
                     [](const WorkoutPlan& a, const WorkoutPlan& b) { return a.date() > b.date(); });
}

void WorkoutBuilderTab::setThresholdPace(double secPerKm) {
    zones_.setThresholdPace(secPerKm);
    refreshWorkoutTable();
    if (pages_->currentIndex() == EditorPage) rebuildSteps();
}

// ---------- Pagina's opbouwen ----------

QWidget* WorkoutBuilderTab::buildListPage() {
    auto* page = new QWidget;
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(16);

    auto* header = new QHBoxLayout;
    header->addWidget(makeLabel("Workouts", "pageTitle"));
    header->addStretch();
    auto* newBtn = GarminUiHelper::makePrimaryButton("Maak een workout");
    header->addWidget(newBtn);
    lay->addLayout(header);

    listStatusLabel_ = new QLabel;
    listStatusLabel_->setMargin(6);
    listStatusLabel_->hide();
    lay->addWidget(listStatusLabel_);

    workoutTable_ = new QTableWidget(0, 5);
    workoutTable_->setObjectName("workoutTable");
    workoutTable_->setHorizontalHeaderLabels({"Naam", "Type", "Geschatte duur", "Stappen", ""});
    workoutTable_->verticalHeader()->hide();
    workoutTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    workoutTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    workoutTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    workoutTable_->setShowGrid(false);
    workoutTable_->setFocusPolicy(Qt::NoFocus);
    workoutTable_->setCursor(Qt::PointingHandCursor);
    workoutTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 5; ++c) workoutTable_->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    workoutTable_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    workoutTable_->verticalHeader()->setDefaultSectionSize(52);
    workoutTable_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    lay->addWidget(workoutTable_);

    emptyListLabel_ = makeLabel("Nog geen workouts. Klik op \"Maak een workout\" om te beginnen.", "mutedText");
    emptyListLabel_->setAlignment(Qt::AlignCenter);
    lay->addWidget(emptyListLabel_);
    lay->addStretch();

    connect(newBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::createNewWorkout);
    connect(workoutTable_, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (column != 4) openWorkout(row);
    });
    return page;
}

QWidget* WorkoutBuilderTab::buildEditorPage() {
    auto* page = new QWidget;
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(10);

    auto* backBtn = new QPushButton("‹  Workouts");
    backBtn->setProperty("btnRole", "link");
    backBtn->setCursor(Qt::PointingHandCursor);
    lay->addWidget(backBtn, 0, Qt::AlignLeft);

    nameEdit_ = new QLineEdit;
    nameEdit_->setProperty("titleEdit", true);
    nameEdit_->setPlaceholderText("Naam van de workout (verplicht)");
    dateEdit_ = GarminUiHelper::makeDateEdit(QDate::currentDate());
    auto* cancelBtn = GarminUiHelper::makeSecondaryButton("Annuleer");
    auto* saveBtn = GarminUiHelper::makePrimaryButton("Sla workout op");

    auto* header = new QHBoxLayout;
    header->setSpacing(12);
    header->addWidget(nameEdit_, 1);
    header->addWidget(dateEdit_);
    header->addSpacing(12);
    header->addWidget(cancelBtn);
    header->addWidget(saveBtn);
    lay->addLayout(header);

    summaryLabel_ = makeLabel("", "mutedText");
    lay->addWidget(summaryLabel_);
    editorStatusLabel_ = new QLabel;
    editorStatusLabel_->setMargin(6);
    editorStatusLabel_->hide();
    lay->addWidget(editorStatusLabel_);

    auto* divider = new QFrame;
    divider->setProperty("divider", true);
    divider->setFixedHeight(1);
    lay->addWidget(divider);
    lay->addSpacing(8);

    // Links: profiel + stappen, rechts: acties en opmerkingen (zoals Garmin Connect)
    auto* body = new QHBoxLayout;
    body->setSpacing(28);

    auto* left = new QVBoxLayout;
    left->setSpacing(12);
    profile_ = new WorkoutProfileWidget;
    left->addWidget(profile_);
    stepsLayout_ = new QVBoxLayout;
    stepsLayout_->setSpacing(10);
    left->addLayout(stepsLayout_);
    left->addStretch();

    auto* right = new QVBoxLayout;
    right->setSpacing(10);
    auto* addStepBtn = GarminUiHelper::makePrimaryButton("+  Voeg stap toe");
    auto* addRepeatBtn = GarminUiHelper::makePrimaryButton("↻  Voeg herhaling toe");
    auto* reorderBtn = new QPushButton("Wijzig volgorde");
    reorderBtn->setProperty("btnRole", "link");
    reorderBtn->setCursor(Qt::PointingHandCursor);
    notesEdit_ = new QPlainTextEdit;
    notesEdit_->setPlaceholderText("Voeg notities toe");
    notesEdit_->setFixedHeight(96);

    right->addWidget(addStepBtn, 0, Qt::AlignLeft);
    right->addWidget(addRepeatBtn, 0, Qt::AlignLeft);
    right->addSpacing(14);
    right->addWidget(reorderBtn, 0, Qt::AlignLeft);
    right->addSpacing(14);
    right->addWidget(makeLabel("Opmerkingen", "sectionTitle"));
    right->addWidget(notesEdit_);
    right->addStretch();

    auto* rightPanel = new QWidget;
    rightPanel->setLayout(right);
    rightPanel->setFixedWidth(280);

    body->addLayout(left, 1);
    body->addWidget(rightPanel, 0, Qt::AlignTop);
    lay->addLayout(body);

    connect(backBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::cancelWorkoutEdits);
    connect(cancelBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::cancelWorkoutEdits);
    connect(saveBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::saveWorkout);
    connect(addStepBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::addStep);
    connect(addRepeatBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::addRepeat);
    connect(reorderBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::enterReorderMode);
    connect(nameEdit_, &QLineEdit::textChanged, this, [this]() {
        if (nameEdit_->property("invalid").toBool()) {
            nameEdit_->setProperty("invalid", false);
            repolish(nameEdit_);
            editorStatusLabel_->hide();
        }
    });
    return page;
}

QWidget* WorkoutBuilderTab::buildReorderPage() {
    auto* page = new QWidget;
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(14);

    auto* header = new QHBoxLayout;
    header->addWidget(makeLabel("Workoutvolgorde wijzigen", "pageTitle"));
    header->addStretch();
    auto* cancelBtn = GarminUiHelper::makeSecondaryButton("Annuleer");
    auto* okBtn = GarminUiHelper::makePrimaryButton("OK");
    header->addWidget(cancelBtn);
    header->addWidget(okBtn);
    lay->addLayout(header);
    lay->addWidget(makeLabel("Sleep de stappen naar de juiste plaats. Een herhaling verplaatst als geheel.", "mutedText"));

    reorderList_ = new QListWidget;
    reorderList_->setObjectName("reorderList");
    reorderList_->setDragDropMode(QAbstractItemView::InternalMove);
    reorderList_->setDefaultDropAction(Qt::MoveAction);
    reorderList_->setSelectionMode(QAbstractItemView::SingleSelection);
    reorderList_->setIconSize(QSize(6, 28));
    reorderList_->setSpacing(4);
    reorderList_->setMinimumHeight(420);
    lay->addWidget(reorderList_);

    connect(cancelBtn, &QPushButton::clicked, this, [this]() { pages_->setCurrentIndex(EditorPage); });
    connect(okBtn, &QPushButton::clicked, this, &WorkoutBuilderTab::confirmReorder);
    return page;
}

// ---------- Overzicht ----------

void WorkoutBuilderTab::refreshWorkoutTable() {
    workoutTable_->setRowCount(static_cast<int>(workouts_.size()));
    for (int row = 0; row < static_cast<int>(workouts_.size()); ++row) {
        const WorkoutPlan& plan = workouts_[static_cast<std::size_t>(row)];
        auto* nameItem = new QTableWidgetItem(plan.displayName());
        QFont bold = nameItem->font();
        bold.setWeight(QFont::DemiBold);
        nameItem->setFont(bold);
        workoutTable_->setItem(row, 0, nameItem);
        workoutTable_->setItem(row, 1, new QTableWidgetItem(plan.hasHardSteps() ? "Interval" : "Duurloop"));
        workoutTable_->setItem(row, 2, new QTableWidgetItem("~" + formatMinutes(plan.estimatedMinutes(zones_))));
        workoutTable_->setItem(row, 3, new QTableWidgetItem(QString::number(plan.stepCount())));

        auto* menuBtn = new QToolButton;
        menuBtn->setText("⋮");
        menuBtn->setProperty("menuButton", true);
        menuBtn->setPopupMode(QToolButton::InstantPopup);
        menuBtn->setCursor(Qt::PointingHandCursor);
        auto* menu = new QMenu(menuBtn);
        menu->addAction("Openen", this, [this, row]() { openWorkout(row); });
        menu->addAction("Dupliceer", this, [this, row]() { duplicateWorkout(row); });
        menu->addAction("Verwijder", this, [this, row]() { deleteWorkout(row); });
        menuBtn->setMenu(menu);
        workoutTable_->setCellWidget(row, 4, menuBtn);
    }
    // Tabel even hoog als zijn rijen; de pagina zelf scrollt.
    workoutTable_->setFixedHeight(workoutTable_->horizontalHeader()->sizeHint().height() +
                                  workoutTable_->verticalHeader()->defaultSectionSize() * workoutTable_->rowCount() + 2);
    workoutTable_->setVisible(!workouts_.empty());
    emptyListLabel_->setVisible(workouts_.empty());
}

void WorkoutBuilderTab::showWorkoutList() {
    stopEditing();
    refreshWorkoutTable();
    pages_->setCurrentIndex(ListPage);
}

void WorkoutBuilderTab::createNewWorkout() {
    draft_ = WorkoutPlan(QString(), QDate::currentDate());
    draft_.addBlock(WorkoutPlan::makeStep(StepKind::Warmup));
    draft_.addBlock(WorkoutPlan::makeStep(StepKind::Run));
    draft_.addBlock(WorkoutPlan::makeStep(StepKind::Cooldown));
    editingWorkoutIndex_ = -1;

    nameEdit_->clear();
    dateEdit_->setDate(draft_.date());
    notesEdit_->clear();
    editorStatusLabel_->hide();
    stopEditing();
    rebuildSteps();
    pages_->setCurrentIndex(EditorPage);
    nameEdit_->setFocus();
}

void WorkoutBuilderTab::openWorkout(int index) {
    if (index < 0 || index >= static_cast<int>(workouts_.size())) return;
    draft_ = workouts_[static_cast<std::size_t>(index)];
    editingWorkoutIndex_ = index;

    nameEdit_->setText(draft_.name());
    dateEdit_->setDate(draft_.date());
    notesEdit_->setPlainText(draft_.notes());
    editorStatusLabel_->hide();
    stopEditing();
    rebuildSteps();
    pages_->setCurrentIndex(EditorPage);
}

void WorkoutBuilderTab::duplicateWorkout(int index) {
    if (index < 0 || index >= static_cast<int>(workouts_.size())) return;
    WorkoutPlan copy = workouts_[static_cast<std::size_t>(index)];
    copy.setName(copy.name() + " (kopie)");
    workouts_.insert(workouts_.begin() + index + 1, copy);
    persistWorkouts();
    refreshWorkoutTable();
}

void WorkoutBuilderTab::deleteWorkout(int index) {
    if (index < 0 || index >= static_cast<int>(workouts_.size())) return;
    const QString name = workouts_[static_cast<std::size_t>(index)].displayName();
    workouts_.erase(workouts_.begin() + index);
    refreshWorkoutTable();
    if (persistWorkouts()) showStatus(listStatusLabel_, QString("Workout \"%1\" verwijderd.").arg(name));
}

// ---------- Editor ----------

void WorkoutBuilderTab::saveWorkout() {
    if (nameEdit_->text().trimmed().isEmpty()) {
        nameEdit_->setProperty("invalid", true);
        repolish(nameEdit_);
        nameEdit_->setFocus();
        showStatus(editorStatusLabel_, "Geef je workout een naam, zodat je hem later terugvindt.", true);
        return;
    }
    if (draft_.blocks().empty()) {
        showStatus(editorStatusLabel_, "Voeg minstens één stap toe.", true);
        return;
    }

    draft_.setName(nameEdit_->text());
    draft_.setDate(dateEdit_->date());
    draft_.setNotes(notesEdit_->toPlainText());

    if (editingWorkoutIndex_ >= 0 && editingWorkoutIndex_ < static_cast<int>(workouts_.size())) {
        // Niets gewijzigd: terug naar de lijst zonder het bestand opnieuw te schrijven.
        if (workouts_[static_cast<std::size_t>(editingWorkoutIndex_)] == draft_) {
            showWorkoutList();
            showStatus(listStatusLabel_, QString("Workout \"%1\" is niet gewijzigd.").arg(draft_.displayName()));
            return;
        }
        workouts_[static_cast<std::size_t>(editingWorkoutIndex_)] = draft_;
    } else {
        workouts_.push_back(draft_);
    }
    sortWorkouts();

    showWorkoutList();
    if (persistWorkouts()) {
        showStatus(listStatusLabel_, QString("Workout \"%1\" opgeslagen.").arg(draft_.displayName()));
    }
}

void WorkoutBuilderTab::cancelWorkoutEdits() {
    showWorkoutList();
}

void WorkoutBuilderTab::addStep() {
    draft_.addBlock(WorkoutPlan::makeStep(StepKind::Run));
    startEditing(static_cast<int>(draft_.blocks().size()) - 1, 0);
}

void WorkoutBuilderTab::addRepeat() {
    draft_.addBlock(WorkoutPlan::makeRepeat());
    stopEditing();
    rebuildSteps();
}

void WorkoutBuilderTab::startEditing(int blockIdx, int stepIdx) {
    editBlock_ = blockIdx;
    editStep_ = stepIdx;
    rebuildSteps();
}

void WorkoutBuilderTab::stopEditing() {
    editBlock_ = -1;
    editStep_ = -1;
}

void WorkoutBuilderTab::duplicateStep(int blockIdx, int stepIdx) {
    PlanBlock& block = draft_.blockAt(static_cast<std::size_t>(blockIdx));
    if (block.isRepeat) {
        const PlanStep copy = block.steps.at(static_cast<std::size_t>(stepIdx));
        block.steps.insert(block.steps.begin() + stepIdx + 1, copy);
    } else {
        draft_.insertBlock(static_cast<std::size_t>(blockIdx) + 1, block);
    }
    stopEditing();
    rebuildSteps();
}

void WorkoutBuilderTab::deleteStep(int blockIdx, int stepIdx) {
    PlanBlock& block = draft_.blockAt(static_cast<std::size_t>(blockIdx));
    if (block.isRepeat && block.steps.size() > 1) {
        block.steps.erase(block.steps.begin() + stepIdx);
    } else {
        draft_.removeBlock(static_cast<std::size_t>(blockIdx));
    }
    stopEditing();
    rebuildSteps();
}

void WorkoutBuilderTab::rebuildSteps() {
    clearLayout(stepsLayout_);
    const auto& blocks = draft_.blocks();
    for (int b = 0; b < static_cast<int>(blocks.size()); ++b) {
        if (blocks[static_cast<std::size_t>(b)].isRepeat) {
            stepsLayout_->addWidget(makeRepeatBlock(b));
        } else if (b == editBlock_) {
            stepsLayout_->addWidget(makeStepEditor(b, 0));
        } else {
            stepsLayout_->addWidget(makeStepCard(b, 0));
        }
    }
    updateSummaryAndProfile();
}

QToolButton* WorkoutBuilderTab::makeStepMenu(int blockIdx, int stepIdx) {
    auto* btn = new QToolButton;
    btn->setText("⋮");
    btn->setProperty("menuButton", true);
    btn->setPopupMode(QToolButton::InstantPopup);
    btn->setCursor(Qt::PointingHandCursor);
    auto* menu = new QMenu(btn);
    menu->addAction("Bewerk", this, [this, blockIdx, stepIdx]() { startEditing(blockIdx, stepIdx); });
    menu->addAction("Dupliceer", this, [this, blockIdx, stepIdx]() { duplicateStep(blockIdx, stepIdx); });
    menu->addAction("Verwijder", this, [this, blockIdx, stepIdx]() { deleteStep(blockIdx, stepIdx); });
    btn->setMenu(menu);
    return btn;
}

QFrame* WorkoutBuilderTab::makeStepCard(int blockIdx, int stepIdx) {
    const PlanStep& step = draft_.blocks()[static_cast<std::size_t>(blockIdx)].steps[static_cast<std::size_t>(stepIdx)];

    // Vereiste 41: dynamic memory allocation (new)
    // Het aantal stapkaarten hangt af van de workout, dus maken we ze tijdens runtime aan met new.
    // Zodra de kaart in een layout komt, wordt de tab haar parent (eigenaar).
    auto* card = new QFrame;
    card->setProperty("stepCard", true);
    card->setProperty("blockIdx", blockIdx);
    card->setProperty("stepIdx", stepIdx);
    card->setCursor(Qt::PointingHandCursor);
    card->installEventFilter(this);

    auto* outer = new QHBoxLayout(card);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto* stripe = new QFrame;
    stripe->setProperty("stepStripe", stripeName(step.kind));
    stripe->setFixedWidth(5);
    outer->addWidget(stripe);

    auto* content = new QVBoxLayout;
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(0);

    auto* headerFrame = new QFrame;
    headerFrame->setProperty("stepHeader", true);
    auto* headerLay = new QHBoxLayout(headerFrame);
    headerLay->setContentsMargins(16, 8, 8, 8);
    headerLay->addWidget(makeLabel(WorkoutPlan::kindLabel(step.kind), "stepTitle"));
    headerLay->addStretch();
    headerLay->addWidget(makeStepMenu(blockIdx, stepIdx));
    content->addWidget(headerFrame);

    auto* bodyLay = new QHBoxLayout;
    bodyLay->setContentsMargins(16, 12, 16, 12);
    bodyLay->setSpacing(48);
    const QString durationCaption = step.durationKind == DurationKind::Distance ? "Totale afstand" : "Duur";
    bodyLay->addWidget(makeValueColumn(durationText(step), durationCaption));
    if (step.durationKind == DurationKind::Distance) {
        bodyLay->addWidget(makeValueColumn(formatMinutes(WorkoutPlan::stepMinutes(step, zones_)), "Geschatte tijd"));
    }
    if (step.targetKind == TargetKind::HeartRateZone) {
        bodyLay->addWidget(makeValueColumn(QString("Zone %1").arg(step.targetZone), "Hartslagzone"));
    } else if (step.targetKind == TargetKind::PaceZone) {
        const Zone zone = zones_.zones().at(static_cast<std::size_t>(std::clamp(step.targetZone, 1, 5) - 1));
        const QString pace = QString("%1 - %2 /km")
                                 .arg(QString::fromStdString(ZoneCalculator::formatPace(zone.fastestSecPerKm)),
                                      QString::fromStdString(ZoneCalculator::formatPace(zone.slowestSecPerKm)));
        bodyLay->addWidget(makeValueColumn(pace, QString("Tempozone %1").arg(step.targetZone)));
    }
    bodyLay->addStretch();
    content->addLayout(bodyLay);

    if (!step.notes.isEmpty()) {
        auto* notes = makeLabel(step.notes, "mutedText");
        notes->setWordWrap(true);
        notes->setContentsMargins(16, 0, 16, 12);
        content->addWidget(notes);
    }

    outer->addLayout(content, 1);
    return card;
}

QFrame* WorkoutBuilderTab::makeStepEditor(int blockIdx, int stepIdx) {
    const PlanStep step = draft_.blocks()[static_cast<std::size_t>(blockIdx)].steps[static_cast<std::size_t>(stepIdx)];

    auto* editor = new QFrame;
    editor->setProperty("stepEditor", true);
    auto* lay = new QVBoxLayout(editor);
    lay->setContentsMargins(0, 0, 0, 16);
    lay->setSpacing(10);

    auto* headerFrame = new QFrame;
    headerFrame->setProperty("stepHeader", true);
    auto* headerLay = new QHBoxLayout(headerFrame);
    headerLay->setContentsMargins(20, 10, 20, 10);
    headerLay->addWidget(new QLabel("Stap wordt bewerkt..."));
    lay->addWidget(headerFrame);

    auto* form = new QVBoxLayout;
    form->setContentsMargins(20, 6, 20, 0);
    form->setSpacing(8);

    // Stapinfo
    form->addWidget(makeLabel("Stapinfo", "sectionTitle"));
    auto* kindCombo = GarminUiHelper::makeComboBox({}, 240);
    for (StepKind k : {StepKind::Warmup, StepKind::Run, StepKind::Recovery, StepKind::Rest, StepKind::Cooldown}) {
        kindCombo->addItem(WorkoutPlan::kindLabel(k), static_cast<int>(k));
    }
    kindCombo->setCurrentIndex(kindCombo->findData(static_cast<int>(step.kind)));
    auto* notesEdit = GarminUiHelper::makeLineEdit("Voeg stapnotities toe", 240);
    notesEdit->setText(step.notes);

    auto* infoRow = new QHBoxLayout;
    infoRow->setSpacing(20);
    auto* kindCol = new QVBoxLayout;
    kindCol->addWidget(makeLabel("Staptype", "fieldLabel"));
    kindCol->addWidget(kindCombo);
    auto* notesCol = new QVBoxLayout;
    notesCol->addWidget(makeLabel("Opmerkingen", "fieldLabel"));
    notesCol->addWidget(notesEdit);
    infoRow->addLayout(kindCol, 1);
    infoRow->addLayout(notesCol, 1);
    form->addLayout(infoRow);

    auto* divider1 = new QFrame;
    divider1->setProperty("divider", true);
    divider1->setFixedHeight(1);
    form->addSpacing(6);
    form->addWidget(divider1);

    // Duur
    form->addWidget(makeLabel("Duur", "sectionTitle"));
    auto* durationCombo = GarminUiHelper::makeComboBox({"Druk op de knop Lap", "Tijd", "Afstand"}, 240);
    durationCombo->setCurrentIndex(static_cast<int>(step.durationKind));
    auto* durationSpin = GarminUiHelper::makeDoubleSpinBox(0.1, 600.0, step.durationValue, 2, 0.5, "", 150);
    auto* durationValueLabel = makeLabel("", "fieldLabel");

    auto* durRow = new QHBoxLayout;
    durRow->setSpacing(20);
    auto* durTypeCol = new QVBoxLayout;
    durTypeCol->addWidget(makeLabel("Type", "fieldLabel"));
    durTypeCol->addWidget(durationCombo);
    auto* durValCol = new QVBoxLayout;
    durValCol->addWidget(durationValueLabel);
    durValCol->addWidget(durationSpin);
    durRow->addLayout(durTypeCol);
    durRow->addLayout(durValCol);
    durRow->addStretch();
    form->addLayout(durRow);

    auto applyDurationMode = [durationCombo, durationSpin, durationValueLabel]() {
        const int mode = durationCombo->currentIndex();
        durationSpin->setVisible(mode != 0);
        durationValueLabel->setVisible(mode != 0);
        durationValueLabel->setText(mode == 1 ? "Minuten" : "Kilometer");
        durationSpin->setSuffix(mode == 1 ? " min" : " km");
    };
    applyDurationMode();
    connect(durationCombo, qOverload<int>(&QComboBox::currentIndexChanged), editor, applyDurationMode);

    auto* divider2 = new QFrame;
    divider2->setProperty("divider", true);
    divider2->setFixedHeight(1);
    form->addSpacing(6);
    form->addWidget(divider2);

    // Intensiteitsdoel
    form->addWidget(makeLabel("Intensiteitsdoel", "sectionTitle"));
    auto* targetCombo = GarminUiHelper::makeComboBox({"Geen doel", "Hartslagzone", "Tempozone"}, 240);
    targetCombo->setCurrentIndex(static_cast<int>(step.targetKind));
    auto* zoneSpin = GarminUiHelper::makeSpinBox(1, 5, step.targetZone, "", 110);
    auto* zoneLabel = makeLabel("Zone", "fieldLabel");

    auto* targetRow = new QHBoxLayout;
    targetRow->setSpacing(20);
    auto* targetTypeCol = new QVBoxLayout;
    targetTypeCol->addWidget(makeLabel("Type", "fieldLabel"));
    targetTypeCol->addWidget(targetCombo);
    auto* zoneCol = new QVBoxLayout;
    zoneCol->addWidget(zoneLabel);
    zoneCol->addWidget(zoneSpin);
    targetRow->addLayout(targetTypeCol);
    targetRow->addLayout(zoneCol);
    targetRow->addStretch();
    form->addLayout(targetRow);

    auto applyTargetMode = [targetCombo, zoneSpin, zoneLabel]() {
        const bool hasTarget = targetCombo->currentIndex() != 0;
        zoneSpin->setVisible(hasTarget);
        zoneLabel->setVisible(hasTarget);
    };
    applyTargetMode();
    connect(targetCombo, qOverload<int>(&QComboBox::currentIndexChanged), editor, applyTargetMode);

    // Knoppen
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* cancelBtn = GarminUiHelper::makeSecondaryButton("Annuleer");
    auto* okBtn = GarminUiHelper::makePrimaryButton("OK");
    buttons->addWidget(cancelBtn);
    buttons->addWidget(okBtn);
    form->addSpacing(6);
    form->addLayout(buttons);
    lay->addLayout(form);

    connect(cancelBtn, &QPushButton::clicked, this, [this]() {
        stopEditing();
        rebuildSteps();
    });
    connect(okBtn, &QPushButton::clicked, this,
            [this, blockIdx, stepIdx, kindCombo, notesEdit, durationCombo, durationSpin, targetCombo, zoneSpin]() {
                PlanStep& s = draft_.blockAt(static_cast<std::size_t>(blockIdx)).steps.at(static_cast<std::size_t>(stepIdx));
                s.kind = static_cast<StepKind>(kindCombo->currentData().toInt());
                s.notes = notesEdit->text().trimmed();
                s.durationKind = static_cast<DurationKind>(durationCombo->currentIndex());
                s.durationValue = durationSpin->value();
                s.targetKind = static_cast<TargetKind>(targetCombo->currentIndex());
                s.targetZone = zoneSpin->value();
                stopEditing();
                rebuildSteps();
            });
    return editor;
}

QFrame* WorkoutBuilderTab::makeRepeatBlock(int blockIdx) {
    const PlanBlock& block = draft_.blocks()[static_cast<std::size_t>(blockIdx)];

    auto* frame = new QFrame;
    frame->setProperty("repeatBlock", true);
    auto* lay = new QVBoxLayout(frame);
    lay->setContentsMargins(14, 10, 14, 14);
    lay->setSpacing(8);

    auto* header = new QHBoxLayout;
    header->addWidget(makeLabel("Herhaal", "stepTitle"));
    auto* countSpin = GarminUiHelper::makeSpinBox(1, 99, block.repeatCount, " ×", 100);
    header->addWidget(countSpin);
    header->addStretch();

    auto* menuBtn = new QToolButton;
    menuBtn->setText("⋮");
    menuBtn->setProperty("menuButton", true);
    menuBtn->setPopupMode(QToolButton::InstantPopup);
    menuBtn->setCursor(Qt::PointingHandCursor);
    auto* menu = new QMenu(menuBtn);
    menu->addAction("Voeg stap toe aan herhaling", this, [this, blockIdx]() {
        PlanBlock& b = draft_.blockAt(static_cast<std::size_t>(blockIdx));
        b.steps.push_back(WorkoutPlan::makeStep(StepKind::Run).steps.front());
        startEditing(blockIdx, static_cast<int>(b.steps.size()) - 1);
    });
    menu->addAction("Dupliceer herhaling", this, [this, blockIdx]() {
        draft_.insertBlock(static_cast<std::size_t>(blockIdx) + 1, draft_.blocks()[static_cast<std::size_t>(blockIdx)]);
        stopEditing();
        rebuildSteps();
    });
    menu->addAction("Verwijder herhaling", this, [this, blockIdx]() {
        draft_.removeBlock(static_cast<std::size_t>(blockIdx));
        stopEditing();
        rebuildSteps();
    });
    menuBtn->setMenu(menu);
    header->addWidget(menuBtn);
    lay->addLayout(header);

    connect(countSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this, blockIdx](int value) {
        draft_.blockAt(static_cast<std::size_t>(blockIdx)).repeatCount = value;
        updateSummaryAndProfile();
    });

    for (int s = 0; s < static_cast<int>(block.steps.size()); ++s) {
        if (blockIdx == editBlock_ && s == editStep_) lay->addWidget(makeStepEditor(blockIdx, s));
        else lay->addWidget(makeStepCard(blockIdx, s));
    }
    return frame;
}

void WorkoutBuilderTab::updateSummaryAndProfile() {
    std::vector<WorkoutProfileWidget::Segment> segments;
    const auto& blocks = draft_.blocks();
    for (int b = 0; b < static_cast<int>(blocks.size()); ++b) {
        const PlanBlock& block = blocks[static_cast<std::size_t>(b)];
        const int reps = block.isRepeat ? block.repeatCount : 1;
        for (int r = 0; r < reps; ++r) {
            for (int s = 0; s < static_cast<int>(block.steps.size()); ++s) {
                const PlanStep& step = block.steps[static_cast<std::size_t>(s)];
                WorkoutProfileWidget::Segment seg;
                seg.minutes = WorkoutPlan::stepMinutes(step, zones_);
                seg.zone = WorkoutPlan::effectiveZone(step);
                seg.kind = step.kind;
                seg.highlighted = (b == editBlock_ && s == editStep_);
                segments.push_back(seg);
            }
        }
    }
    profile_->setSegments(segments);

    summaryLabel_->setText(QString("%1 stappen  •  Geschatte duur ~%2  •  %3")
                               .arg(draft_.stepCount())
                               .arg(formatMinutes(draft_.estimatedMinutes(zones_)))
                               .arg(draft_.hasHardSteps() ? "Interval" : "Duurloop"));
}

// ---------- Volgorde wijzigen ----------

void WorkoutBuilderTab::enterReorderMode() {
    stopEditing();
    reorderList_->clear();
    const auto& blocks = draft_.blocks();
    for (int b = 0; b < static_cast<int>(blocks.size()); ++b) {
        const PlanBlock& block = blocks[static_cast<std::size_t>(b)];
        QString text;
        if (block.isRepeat) {
            QStringList parts;
            for (const PlanStep& s : block.steps) parts << shortStepText(s);
            text = QString("⠿   Herhaal %1×\n      %2").arg(block.repeatCount).arg(parts.join("  +  "));
        } else {
            const PlanStep& s = block.steps.front();
            text = QString("⠿   %1\n      %2").arg(WorkoutPlan::kindLabel(s.kind), durationText(s));
        }
        auto* item = new QListWidgetItem(stripeIcon(block.steps.front().kind), text);
        item->setData(Qt::UserRole, b);
        reorderList_->addItem(item);
    }
    pages_->setCurrentIndex(ReorderPage);
}

void WorkoutBuilderTab::confirmReorder() {
    std::vector<PlanBlock> reordered;
    reordered.reserve(draft_.blocks().size());
    for (int row = 0; row < reorderList_->count(); ++row) {
        const int original = reorderList_->item(row)->data(Qt::UserRole).toInt();
        reordered.push_back(draft_.blocks()[static_cast<std::size_t>(original)]);
    }
    draft_.setBlocks(reordered);
    rebuildSteps();
    pages_->setCurrentIndex(EditorPage);
}

// ---------- Overige ----------

bool WorkoutBuilderTab::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress && watched->property("stepCard").toBool()) {
        startEditing(watched->property("blockIdx").toInt(), watched->property("stepIdx").toInt());
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void WorkoutBuilderTab::showStatus(QLabel* label, const QString& text, bool isError) {
    label->setText(text);
    label->setProperty("statusError", isError);
    label->setProperty("statusInfo", !isError);
    repolish(label);
    label->show();
}

} // namespace endurancehub
