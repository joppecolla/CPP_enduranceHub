#pragma once

#include "models/GearPrModels.h"
#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSpinBox;

namespace endurancehub {

class GearPrTab : public QWidget {
    Q_OBJECT

public:
    explicit GearPrTab(QWidget* parent = nullptr);

private slots:
    void onAddShoe();
    void onAddKmToSelectedShoe();
    void onRemoveSelectedShoe();
    void onShoeSelectionChanged(int row);
    void onSaveOrUpdatePr();
    void onDeleteSelectedPr();
    void onSaveClicked();
    void onReloadClicked();

private:
    void seedDefaultsAndSave();
    void refreshShoeUi();
    void refreshPrUi();
    void setStatusMessage(const QString& msg, bool isError = false);

    Repository<RunningShoe> shoes_;
    Repository<PersonalRecord> prs_;

    QListWidget* shoeList_;
    QLabel* selectedShoeTitle_;
    QLabel* selectedShoeMeta_;
    QProgressBar* shoeWearBar_;
    QDoubleSpinBox* addKmSpin_;
    QPushButton* addKmBtn_;
    QPushButton* removeShoeBtn_;

    QLineEdit* newShoeName_;
    QDoubleSpinBox* newShoeCurrentKm_;
    QDoubleSpinBox* newShoeMaxKm_;
    QPushButton* addShoeBtn_;

    QListWidget* prList_;
    QComboBox* prDistanceCombo_;
    QLineEdit* prCustomDistance_;
    QSpinBox* prHours_;
    QSpinBox* prMinutes_;
    QSpinBox* prSeconds_;
    QLineEdit* prDateEdit_;
    QPushButton* savePrBtn_;
    QPushButton* deletePrBtn_;

    QPushButton* saveBtn_;
    QPushButton* reloadBtn_;
    QLabel* statusLbl_;
};

} // namespace endurancehub