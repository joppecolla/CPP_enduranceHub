#include "ui/GearPrTab.h"

#include <QComboBox>
#include <QDate>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace endurancehub {

namespace {

QFrame* makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("class", "card");
    card->setStyleSheet(
        "QFrame.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("class", "cardTitle");
    title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b; letter-spacing: 0.5px;");
    outer->addWidget(title);
    outer->addLayout(contentLayout);
    return card;
}

QLineEdit* makeCleanLineEdit(const QString& placeholder, int minW = 140) {
    auto* le = new QLineEdit;
    le->setPlaceholderText(placeholder);
    le->setMinimumHeight(36);
    le->setMinimumWidth(minW);
    le->setStyleSheet(
        "QLineEdit { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 12px; font-size: 13px; }"
        "QLineEdit:hover { border-color: #007cc3; }"
        "QLineEdit:focus { border-color: #007cc3; }");
    return le;
}

QComboBox* makeCleanCombo(const QStringList& items) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setMinimumWidth(150);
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

void styleCleanSpinBox(QAbstractSpinBox* sb, int minW = 95) {
    sb->setMinimumHeight(36);
    sb->setMinimumWidth(minW);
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

QPushButton* makePrimaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    btn->setStyleSheet(
        "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #0066a1; border-color: #0066a1; }");
    return btn;
}

QPushButton* makeSecondaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    btn->setStyleSheet(
        "QPushButton { background-color: #f8fafc; color: #334155; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { border-color: #007cc3; color: #007cc3; }");
    return btn;
}

} // namespace

GearPrTab::GearPrTab(QWidget* parent)
    : QWidget(parent),
    shoeList_(new QListWidget),
    selectedShoeTitle_(new QLabel("Geen paar geselecteerd")),
    selectedShoeMeta_(new QLabel),
    shoeWearBar_(new QProgressBar),
    addKmSpin_(new QDoubleSpinBox),
    addKmBtn_(makePrimaryButton("+ km toevoegen")),
    removeShoeBtn_(makeSecondaryButton("Paar verwijderen")),
    newShoeName_(makeCleanLineEdit("Merk en model (bijv. Hoka Mach 6)", 190)),
    newShoeCurrentKm_(new QDoubleSpinBox),
    newShoeMaxKm_(new QDoubleSpinBox),
    addShoeBtn_(makeSecondaryButton("Paar toevoegen")),
    prList_(new QListWidget),
    prDistanceCombo_(makeCleanCombo({"5 km", "10 km", "15 km", "Halve marathon", "Marathon", "Eigen"})),
    prCustomDistance_(makeCleanLineEdit("Eigen afstand (bijv. 3 km)", 150)),
    prHours_(new QSpinBox),
    prMinutes_(new QSpinBox),
    prSeconds_(new QSpinBox),
    prDateEdit_(makeCleanLineEdit("JJJJ-MM-DD", 125)),
    savePrBtn_(makePrimaryButton("PR opslaan / bijwerken")),
    deletePrBtn_(makeSecondaryButton("Verwijderen")),
    saveBtn_(makePrimaryButton("Opslaan")),
    reloadBtn_(makeSecondaryButton("Opnieuw laden")),
    statusLbl_(new QLabel) {
    shoeList_->setMinimumHeight(140);
    shoeList_->setStyleSheet(
        "QListWidget { background-color: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; "
        "padding: 4px; font-size: 13px; color: #0f172a; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 6px; }"
        "QListWidget::item:selected { background-color: #e0f2fe; color: #0f172a; font-weight: 600; }");

    selectedShoeTitle_->setStyleSheet("font-size: 15px; font-weight: 700; color: #0f172a;");
    selectedShoeMeta_->setStyleSheet("font-size: 12px; color: #64748b;");

    shoeWearBar_->setRange(0, 100);
    shoeWearBar_->setValue(0);
    shoeWearBar_->setTextVisible(true);
    shoeWearBar_->setFormat("%p% slijtage");
    shoeWearBar_->setMinimumHeight(18);
    shoeWearBar_->setStyleSheet(
        "QProgressBar { background-color: #e2e8f0; border: none; border-radius: 6px; "
        "text-align: center; font-size: 11px; font-weight: 600; color: #0f172a; }"
        "QProgressBar::chunk { background-color: #007cc3; border-radius: 6px; }");

    addKmSpin_->setRange(0.5, 200.0);
    addKmSpin_->setDecimals(1);
    addKmSpin_->setSingleStep(5.0);
    addKmSpin_->setValue(10.0);
    addKmSpin_->setSuffix(" km");
    styleCleanSpinBox(addKmSpin_, 105);

    newShoeCurrentKm_->setRange(0.0, 5000.0);
    newShoeCurrentKm_->setDecimals(1);
    newShoeCurrentKm_->setSingleStep(10.0);
    newShoeCurrentKm_->setValue(0.0);
    newShoeCurrentKm_->setSuffix(" km");
    styleCleanSpinBox(newShoeCurrentKm_, 105);

    newShoeMaxKm_->setRange(100.0, 3000.0);
    newShoeMaxKm_->setDecimals(0);
    newShoeMaxKm_->setSingleStep(50.0);
    newShoeMaxKm_->setValue(800.0);
    newShoeMaxKm_->setSuffix(" km max");
    styleCleanSpinBox(newShoeMaxKm_, 115);

    prList_->setMinimumHeight(170);
    prList_->setStyleSheet(
        "QListWidget { background-color: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; "
        "padding: 4px; font-size: 13px; color: #0f172a; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 6px; }"
        "QListWidget::item:selected { background-color: #e0f2fe; color: #0f172a; font-weight: 600; }");

    prCustomDistance_->setVisible(false);

    prHours_->setRange(0, 12);
    prHours_->setValue(0);
    prHours_->setSuffix(" u");
    styleCleanSpinBox(prHours_, 80);

    prMinutes_->setRange(0, 59);
    prMinutes_->setValue(48);
    prMinutes_->setSuffix(" m");
    styleCleanSpinBox(prMinutes_, 80);

    prSeconds_->setRange(0, 59);
    prSeconds_->setValue(46);
    prSeconds_->setSuffix(" s");
    styleCleanSpinBox(prSeconds_, 80);

    prDateEdit_->setText(QDate::currentDate().toString("yyyy-MM-dd"));

    auto* wearBox = new QVBoxLayout;
    wearBox->setSpacing(6);
    wearBox->addWidget(selectedShoeTitle_);
    wearBox->addWidget(selectedShoeMeta_);
    wearBox->addWidget(shoeWearBar_);

    auto* addKmRow = new QHBoxLayout;
    addKmRow->setSpacing(8);
    addKmRow->addWidget(addKmSpin_);
    addKmRow->addWidget(addKmBtn_);
    addKmRow->addWidget(removeShoeBtn_);
    addKmRow->addStretch();
    wearBox->addLayout(addKmRow);

    auto* newShoeGrid = new QGridLayout;
    newShoeGrid->setHorizontalSpacing(8);
    newShoeGrid->setVerticalSpacing(8);
    newShoeGrid->addWidget(new QLabel("Nieuw paar:"), 0, 0);
    newShoeGrid->addWidget(newShoeName_, 0, 1, 1, 2);
    newShoeGrid->addWidget(newShoeCurrentKm_, 1, 0);
    newShoeGrid->addWidget(newShoeMaxKm_, 1, 1);
    newShoeGrid->addWidget(addShoeBtn_, 1, 2);

    auto* shoeLayout = new QVBoxLayout;
    shoeLayout->setSpacing(12);
    shoeLayout->addWidget(shoeList_);
    shoeLayout->addLayout(wearBox);
    shoeLayout->addLayout(newShoeGrid);
    QFrame* shoeCard = makeCard("Loopschoenen & slijtage", shoeLayout);

    auto* prDistRow = new QHBoxLayout;
    prDistRow->setSpacing(8);
    prDistRow->addWidget(prDistanceCombo_);
    prDistRow->addWidget(prCustomDistance_);
    prDistRow->addStretch();

    auto* prTimeRow = new QHBoxLayout;
    prTimeRow->setSpacing(8);
    prTimeRow->addWidget(prHours_);
    prTimeRow->addWidget(prMinutes_);
    prTimeRow->addWidget(prSeconds_);
    prTimeRow->addWidget(prDateEdit_);
    prTimeRow->addStretch();

    auto* prBtnRow = new QHBoxLayout;
    prBtnRow->setSpacing(8);
    prBtnRow->addWidget(savePrBtn_);
    prBtnRow->addWidget(deletePrBtn_);
    prBtnRow->addStretch();

    auto* prLayout = new QVBoxLayout;
    prLayout->setSpacing(12);
    prLayout->addWidget(prList_);
    prLayout->addLayout(prDistRow);
    prLayout->addLayout(prTimeRow);
    prLayout->addLayout(prBtnRow);
    QFrame* prCard = makeCard("Persoonlijke records (PR's)", prLayout);

    auto* footerRow = new QHBoxLayout;
    footerRow->setSpacing(10);
    footerRow->addWidget(saveBtn_);
    footerRow->addWidget(reloadBtn_);
    footerRow->addWidget(statusLbl_, 1);

    auto* scrollContainer = new QWidget;
    auto* mainLayout = new QVBoxLayout(scrollContainer);
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);

    auto* cardsRow = new QHBoxLayout;
    cardsRow->setSpacing(18);
    cardsRow->addWidget(shoeCard, 1);
    cardsRow->addWidget(prCard, 1);

    mainLayout->addLayout(cardsRow);
    mainLayout->addLayout(footerRow);
    mainLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContainer);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(scrollArea);

    connect(shoeList_, &QListWidget::currentRowChanged, this, &GearPrTab::onShoeSelectionChanged);
    connect(addKmBtn_, &QPushButton::clicked, this, &GearPrTab::onAddKmToSelectedShoe);
    connect(removeShoeBtn_, &QPushButton::clicked, this, &GearPrTab::onRemoveSelectedShoe);
    connect(addShoeBtn_, &QPushButton::clicked, this, &GearPrTab::onAddShoe);
    connect(prDistanceCombo_, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        prCustomDistance_->setVisible(text == "Eigen");
    });
    connect(savePrBtn_, &QPushButton::clicked, this, &GearPrTab::onSaveOrUpdatePr);
    connect(deletePrBtn_, &QPushButton::clicked, this, &GearPrTab::onDeleteSelectedPr);
    connect(saveBtn_, &QPushButton::clicked, this, &GearPrTab::onSaveClicked);
    connect(reloadBtn_, &QPushButton::clicked, this, &GearPrTab::onReloadClicked);

    const QString path = GearPrStorage::projectDataFilePath();
    try {
        GearPrStorage::loadFromFile(path, shoes_, prs_);
        setStatusMessage("Geladen uit " + path);
    } catch (const GearPrException&) {
        seedDefaultsAndSave();
        setStatusMessage("Standaarddata aangemaakt in " + path);
    }

    refreshShoeUi();
    refreshPrUi();
}

void GearPrTab::seedDefaultsAndSave() {
    shoes_.clear();
    prs_.clear();

    shoes_.add(RunningShoe("Dagelijkse trainer", 210.0, 800.0, "2026-08-15"));
    shoes_.add(RunningShoe("Wedstrijd- / temposchoen", 85.0, 500.0, "2026-09-20"));

    prs_.add(PersonalRecord("5 km", 23 * 60 + 44, "2026-09-20"));
    prs_.add(PersonalRecord("10 km", 48 * 60 + 46, "2026-10-11"));
    prs_.add(PersonalRecord("15 km", 1 * 3600 + 13 * 60 + 38, "2026-10-11"));
    prs_.add(PersonalRecord("Halve marathon", 1 * 3600 + 43 * 60 + 59, "2026-10-11"));
    prs_.add(PersonalRecord("Marathon", 3 * 3600 + 53 * 60 + 42, "2026-04-19"));

    try {
        GearPrStorage::saveToFile(GearPrStorage::projectDataFilePath(), shoes_, prs_);
    } catch (const GearPrException&) {
        // Negeer als wegschrijven bij opstart niet lukt; gebruiker kan handmatig opslaan
    }
}

void GearPrTab::onAddShoe() {
    try {
        RunningShoe shoe(newShoeName_->text().trimmed(),
                         newShoeCurrentKm_->value(),
                         newShoeMaxKm_->value(),
                         QDate::currentDate().toString("yyyy-MM-dd"));
        shoes_.add(shoe);
        newShoeName_->clear();
        newShoeCurrentKm_->setValue(0.0);
        refreshShoeUi();
        shoeList_->setCurrentRow(static_cast<int>(shoes_.size()) - 1);
        setStatusMessage("Nieuw paar schoenen toegevoegd.");
    } catch (const GearPrException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onAddKmToSelectedShoe() {
    const int row = shoeList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= shoes_.size()) {
        setStatusMessage("Selecteer eerst een paar schoenen.", true);
        return;
    }

    try {
        shoes_.at(static_cast<std::size_t>(row)).addKilometers(addKmSpin_->value());
        refreshShoeUi();
        shoeList_->setCurrentRow(row);
        setStatusMessage(QString("%1 km bijgeschreven.").arg(addKmSpin_->value(), 0, 'f', 1));
    } catch (const GearPrException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onRemoveSelectedShoe() {
    const int row = shoeList_->currentRow();
    if (row < 0 || !shoes_.removeAt(static_cast<std::size_t>(row))) {
        setStatusMessage("Selecteer eerst een paar om te verwijderen.", true);
        return;
    }
    refreshShoeUi();
    setStatusMessage("Paar schoenen verwijderd.");
}

void GearPrTab::onShoeSelectionChanged(int row) {
    if (row < 0 || static_cast<std::size_t>(row) >= shoes_.size()) {
        selectedShoeTitle_->setText("Geen paar geselecteerd");
        selectedShoeMeta_->clear();
        shoeWearBar_->setValue(0);
        return;
    }

    const RunningShoe& shoe = shoes_.at(static_cast<std::size_t>(row));
    const double pct = shoe.wearPercentage();
    const double remaining = std::max(0.0, shoe.maxKm() - shoe.currentKm());

    selectedShoeTitle_->setText(shoe.name());
    selectedShoeMeta_->setText(
        QString("%1 / %2 km  •  Nog ca. %3 km resterend")
            .arg(shoe.currentKm(), 0, 'f', 1)
            .arg(shoe.maxKm(), 0, 'f', 0)
            .arg(remaining, 0, 'f', 0));

    shoeWearBar_->setValue(std::clamp(static_cast<int>(std::lround(pct)), 0, 100));
    if (pct >= 85.0) {
        shoeWearBar_->setStyleSheet(
            "QProgressBar { background-color: #e2e8f0; border: none; border-radius: 6px; "
            "text-align: center; font-size: 11px; font-weight: 600; color: #0f172a; }"
            "QProgressBar::chunk { background-color: #d97706; border-radius: 6px; }");
    } else {
        shoeWearBar_->setStyleSheet(
            "QProgressBar { background-color: #e2e8f0; border: none; border-radius: 6px; "
            "text-align: center; font-size: 11px; font-weight: 600; color: #0f172a; }"
            "QProgressBar::chunk { background-color: #007cc3; border-radius: 6px; }");
    }
}

void GearPrTab::onSaveOrUpdatePr() {
    QString distLabel = prDistanceCombo_->currentText();
    if (distLabel == "Eigen") {
        distLabel = prCustomDistance_->text().trimmed();
    }

    const int totalSec = prHours_->value() * 3600 + prMinutes_->value() * 60 + prSeconds_->value();
    const QString dateStr = prDateEdit_->text().trimmed();

    try {
        if (distLabel.isEmpty()) {
            throw GearPrException("Vul een afstand in voor het PR.");
        }
        if (totalSec <= 0) {
            throw GearPrException("Vul een geldige eindtijd in.");
        }

        bool updated = false;
        for (std::size_t i = 0; i < prs_.size(); ++i) {
            if (prs_.at(i).name().compare(distLabel, Qt::CaseInsensitive) == 0) {
                prs_.at(i).setTotalSeconds(totalSec);
                prs_.at(i).setDateStr(dateStr);
                updated = true;
                break;
            }
        }

        if (!updated) {
            prs_.add(PersonalRecord(distLabel, totalSec, dateStr));
        }

        refreshPrUi();
        setStatusMessage(updated ? "PR bijgewerkt." : "Nieuw PR opgeslagen.");
    } catch (const GearPrException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onDeleteSelectedPr() {
    const int row = prList_->currentRow();
    if (row < 0 || !prs_.removeAt(static_cast<std::size_t>(row))) {
        setStatusMessage("Selecteer een PR om te verwijderen.", true);
        return;
    }
    refreshPrUi();
    setStatusMessage("PR verwijderd.");
}

void GearPrTab::onSaveClicked() {
    try {
        const QString path = GearPrStorage::projectDataFilePath();
        GearPrStorage::saveToFile(path, shoes_, prs_);
        setStatusMessage("Opgeslagen in " + path);
    } catch (const GearPrException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onReloadClicked() {
    try {
        const QString path = GearPrStorage::projectDataFilePath();
        GearPrStorage::loadFromFile(path, shoes_, prs_);
        refreshShoeUi();
        refreshPrUi();
        setStatusMessage("Opnieuw geladen uit " + path);
    } catch (const GearPrException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::refreshShoeUi() {
    shoeList_->clear();
    for (const RunningShoe& shoe : shoes_.all()) {
        shoeList_->addItem(shoe.summaryLine());
    }
    if (!shoes_.empty()) {
        shoeList_->setCurrentRow(0);
        onShoeSelectionChanged(0);
    } else {
        onShoeSelectionChanged(-1);
    }
}

void GearPrTab::refreshPrUi() {
    prList_->clear();
    for (const PersonalRecord& pr : prs_.all()) {
        prList_->addItem(pr.summaryLine());
    }
}

void GearPrTab::setStatusMessage(const QString& msg, bool isError) {
    statusLbl_->setText(msg);
    statusLbl_->setStyleSheet(
        isError
            ? "font-size: 12px; font-weight: 600; color: #b91c1c;"
            : "font-size: 12px; color: #64748b;");
}

} // namespace endurancehub