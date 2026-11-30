#pragma once

#include "models/BuildWeatherModels.h"
#include <QWidget>
#include <vector>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace endurancehub {

class BuildWeatherChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit BuildWeatherChartWidget(QWidget* parent = nullptr);
    void setWeeks(const std::vector<TrainingWeekPlan>& weeks);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<TrainingWeekPlan> weeks_;
};

class BuildWeatherTab : public QWidget {
    Q_OBJECT

public:
    explicit BuildWeatherTab(QWidget* parent = nullptr);

private slots:
    void onWeekSelected(int row);
    void onSaveOrAddWeek();
    void onDeleteSelectedWeek();
    void onSaveToFile();
    void onReloadFromFile();

private:
    void refreshUi();
    void setStatusMessage(const QString& msg, bool isError = false);

    std::vector<TrainingWeekPlan> weeks_;

    QLabel* totalVolumeVal_;
    QLabel* avgWeatherVal_;
    QLabel* paceHrVal_;
    QLabel* toughestWeekBadge_;
    QLabel* adviceLbl_;

    QListWidget* weekList_;
    QLineEdit* weekLabelEdit_;
    QComboBox* focusCombo_;
    QDoubleSpinBox* plannedKmSpin_;
    QDoubleSpinBox* completedKmSpin_;
    QDoubleSpinBox* tempSpin_;
    QDoubleSpinBox* windSpin_;
    QComboBox* weatherCombo_;
    QSpinBox* paceMinSpin_;
    QSpinBox* paceSecSpin_;
    QSpinBox* targetHrSpin_;

    QPushButton* applyWeekBtn_;
    QPushButton* deleteWeekBtn_;
    QPushButton* saveFileBtn_;
    QPushButton* reloadFileBtn_;
    QLabel* statusLbl_;

    BuildWeatherChartWidget* chartWidget_;
};

} // namespace endurancehub