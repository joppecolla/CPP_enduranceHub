#pragma once

#include <QDialog>
#include <QString>

class QLineEdit;
class QSpinBox;

namespace endurancehub {

// Ochtend-check-in: vraagt de slaapscore en slaapduur van vandaag.
class SleepDialog : public QDialog {
    Q_OBJECT
public:
    explicit SleepDialog(QWidget* parent = nullptr);

    int score() const;
    QString duration() const;

private:
    QSpinBox* scoreSpin;
    QLineEdit* durationEdit;
};

} // namespace endurancehub
