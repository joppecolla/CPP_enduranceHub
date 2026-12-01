#include "ui/GearPrTab.h"

#include <QComboBox>
#include <QDate>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "ui/GarminUiHelper.h"

namespace endurancehub {

GearPrTab::GearPrTab(QWidget* parent)
    : QWidget(parent),
      shoeList_(GarminUiHelper::makeListWidget(140)),
      selectedShoeTitle_(new QLabel("Geen paar geselecteerd")),
      selectedShoeMeta_(new QLabel),
      shoeWearBar_(new QProgressBar),
      addKmSpin_(GarminUiHelper::makeDoubleSpinBox(0.5, 200.0, 10.0, 1, 5.0, " km", 105)),
      addKmBtn_(GarminUiHelper::makePrimaryButton("+ km toevoegen")),
      removeShoeBtn_(GarminUiHelper::makeSecondaryButton("Paar verwijderen")),
      newShoeName_(GarminUiHelper::makeLineEdit("Merk en model (bijv. Hoka Mach 6)", 190)),
      newShoeCurrentKm_(GarminUiHelper::makeDoubleSpinBox(0.0, 5000.0, 0.0, 1, 10.0, " km", 105)),
      newShoeMaxKm_(GarminUiHelper::makeDoubleSpinBox(100.0, 3000.0, 800.0, 0, 50.0, " km max", 115)),
      addShoeBtn_(GarminUiHelper::makeSecondaryButton("Paar toevoegen")),
      prList_(GarminUiHelper::makeListWidget(170)),
      prDistanceCombo_(GarminUiHelper::makeComboBox({"5 km", "10 km", "15 km", "Halve marathon", "Marathon", "Eigen"}, 150)),
      prCustomDistance_(GarminUiHelper::makeLineEdit("Eigen afstand (bijv. 3 km)", 150)),
      prHours_(GarminUiHelper::makeSpinBox(0, 12, 0, " u", 80)),
      prMinutes_(GarminUiHelper::makeSpinBox(0, 59, 48, " m", 80)),
      prSeconds_(GarminUiHelper::makeSpinBox(0, 59, 46, " s", 80)),
      prDateEdit_(GarminUiHelper::makeLineEdit("JJJJ-MM-DD", 125)),
      savePrBtn_(GarminUiHelper::makePrimaryButton("PR opslaan / bijwerken")),
      deletePrBtn_(GarminUiHelper::makeSecondaryButton("Verwijderen")),
      saveBtn_(GarminUiHelper::makePrimaryButton("Opslaan")),
      reloadBtn_(GarminUiHelper::makeSecondaryButton("Opnieuw laden")),
      statusLbl_(new QLabel) {
    selectedShoeTitle_->setStyleSheet("font-size: 15px; font-weight: 700; color: #0f172a;");
    selectedShoeMeta_->setProperty("mutedText", true);

    shoeWearBar_->setRange(0, 100);
    shoeWearBar_->setValue(0);
    shoeWearBar_->setTextVisible(true);
    shoeWearBar_->setFormat("%p% slijtage");
    shoeWearBar_->setMinimumHeight(18);
    updateWearBarStyle(0.0);

    prCustomDistance_->setVisible(false);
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
    newShoeGrid->addWidget(GarminUiHelper::makeSectionLabel("Nieuw paar:"), 0, 0);
    newShoeGrid->addWidget(newShoeName_, 0, 1, 1, 2);
    newShoeGrid->addWidget(newShoeCurrentKm_, 1, 0);
    newShoeGrid->addWidget(newShoeMaxKm_, 1, 1);
    newShoeGrid->addWidget(addShoeBtn_, 1, 2);

    auto* shoeLayout = new QVBoxLayout;
    shoeLayout->setSpacing(12);
    shoeLayout->addWidget(shoeList_);
    shoeLayout->addLayout(wearBox);
    shoeLayout->addLayout(newShoeGrid);
    QFrame* shoeCard = GarminUiHelper::makeCard("Loopschoenen & slijtage", shoeLayout);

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
    QFrame* prCard = GarminUiHelper::makeCard("Persoonlijke records (PR's)", prLayout);

    auto* footerRow = new QHBoxLayout;
    footerRow->setSpacing(10);
    footerRow->addWidget(saveBtn_);
    footerRow->addWidget(reloadBtn_);
    footerRow->addWidget(statusLbl_, 1);

    auto* cardsRow = new QHBoxLayout;
    cardsRow->setSpacing(18);
    cardsRow->addWidget(shoeCard, 1);
    cardsRow->addWidget(prCard, 1);

    auto* mainLayout = new QVBoxLayout;
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);
    mainLayout->addLayout(cardsRow);
    mainLayout->addLayout(footerRow);
    mainLayout->addStretch();

    GarminUiHelper::setupScrollableTab(this, mainLayout);

    const QString primaryBtnStyle =
        "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #0066a1; border-color: #0066a1; color: #ffffff; }"
        "QPushButton:disabled { background-color: #93c5fd; border-color: #93c5fd; color: #ffffff; }";
    addKmBtn_->setStyleSheet(primaryBtnStyle);
    savePrBtn_->setStyleSheet(primaryBtnStyle);
    saveBtn_->setStyleSheet(primaryBtnStyle);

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
        GarminUiHelper::setStatus(statusLbl_, "Geladen uit " + path);
    } catch (const GearPrException&) {
        seedDefaultsAndSave();
        GarminUiHelper::setStatus(statusLbl_, "Standaarddata aangemaakt in " + path);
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

void GearPrTab::updateWearBarStyle(double wearPct) {
    const QString chunkColor = (wearPct >= 85.0) ? QStringLiteral("#d97706") : QStringLiteral("#007cc3");
    shoeWearBar_->setStyleSheet(
        QString("QProgressBar { background-color: #e2e8f0; border: none; border-radius: 6px; "
                "text-align: center; font-size: 11px; font-weight: 600; color: #0f172a; }"
                "QProgressBar::chunk { background-color: %1; border-radius: 6px; }")
            .arg(chunkColor));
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
        GarminUiHelper::setStatus(statusLbl_, "Nieuw paar schoenen toegevoegd.");
    } catch (const GearPrException& ex) {
        GarminUiHelper::setStatus(statusLbl_, QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onAddKmToSelectedShoe() {
    const int row = shoeList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= shoes_.size()) {
        GarminUiHelper::setStatus(statusLbl_, "Selecteer eerst een paar schoenen.", true);
        return;
    }

    try {
        shoes_.at(static_cast<std::size_t>(row)).addKilometers(addKmSpin_->value());
        refreshShoeUi();
        shoeList_->setCurrentRow(row);
        GarminUiHelper::setStatus(statusLbl_, QString("%1 km bijgeschreven.").arg(addKmSpin_->value(), 0, 'f', 1));
    } catch (const GearPrException& ex) {
        GarminUiHelper::setStatus(statusLbl_, QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onRemoveSelectedShoe() {
    const int row = shoeList_->currentRow();
    if (row < 0 || !shoes_.removeAt(static_cast<std::size_t>(row))) {
        GarminUiHelper::setStatus(statusLbl_, "Selecteer eerst een paar om te verwijderen.", true);
        return;
    }
    refreshShoeUi();
    GarminUiHelper::setStatus(statusLbl_, "Paar schoenen verwijderd.");
}

void GearPrTab::onShoeSelectionChanged(int row) {
    if (row < 0 || static_cast<std::size_t>(row) >= shoes_.size()) {
        selectedShoeTitle_->setText("Geen paar geselecteerd");
        selectedShoeMeta_->clear();
        shoeWearBar_->setValue(0);
        updateWearBarStyle(0.0);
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
    updateWearBarStyle(pct);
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
        GarminUiHelper::setStatus(statusLbl_, updated ? "PR bijgewerkt." : "Nieuw PR opgeslagen.");
    } catch (const GearPrException& ex) {
        GarminUiHelper::setStatus(statusLbl_, QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onDeleteSelectedPr() {
    const int row = prList_->currentRow();
    if (row < 0 || !prs_.removeAt(static_cast<std::size_t>(row))) {
        GarminUiHelper::setStatus(statusLbl_, "Selecteer een PR om te verwijderen.", true);
        return;
    }
    refreshPrUi();
    GarminUiHelper::setStatus(statusLbl_, "PR verwijderd.");
}

void GearPrTab::onSaveClicked() {
    try {
        const QString path = GearPrStorage::projectDataFilePath();
        GearPrStorage::saveToFile(path, shoes_, prs_);
        GarminUiHelper::setStatus(statusLbl_, "Opgeslagen in " + path);
    } catch (const GearPrException& ex) {
        GarminUiHelper::setStatus(statusLbl_, QString::fromStdString(ex.what()), true);
    }
}

void GearPrTab::onReloadClicked() {
    try {
        const QString path = GearPrStorage::projectDataFilePath();
        GearPrStorage::loadFromFile(path, shoes_, prs_);
        refreshShoeUi();
        refreshPrUi();
        GarminUiHelper::setStatus(statusLbl_, "Opnieuw geladen uit " + path);
    } catch (const GearPrException& ex) {
        GarminUiHelper::setStatus(statusLbl_, QString::fromStdString(ex.what()), true);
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

} // namespace endurancehub