#include "ui/sleepdialog.h"

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace endurancehub {

SleepDialog::SleepDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Ochtend check-in • Slaapscore");
    setModal(true);
    setFixedWidth(340);
    // De opmaak van het venster staat in appStyleSheet() (QDialog[sleepDialog="true"])
    setProperty("sleepDialog", true);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(12);
    layout->setContentsMargins(20, 20, 20, 20);

    auto* title = new QLabel("Slaapscore van vandaag");
    title->setProperty("dialogTitle", true);
    layout->addWidget(title);

    auto* sub = new QLabel("Wordt vastgezet tot morgen en opgeslagen voor je weekgrafiek.");
    sub->setWordWrap(true);
    sub->setProperty("dialogSub", true);
    layout->addWidget(sub);

    layout->addWidget(new QLabel("Slaapscore (0 - 100):"));
    scoreSpin = new QSpinBox();
    scoreSpin->setRange(0, 100);
    scoreSpin->setValue(76);
    layout->addWidget(scoreSpin);

    layout->addWidget(new QLabel("Tijdsduur (bv. 7u 17m):"));
    durationEdit = new QLineEdit("7u 30m");
    layout->addWidget(durationEdit);

    auto* saveBtn = new QPushButton("Opslaan & vastzetten");
    connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(saveBtn);
}

int SleepDialog::score() const { return scoreSpin->value(); }

QString SleepDialog::duration() const { return durationEdit->text().trimmed(); }

} // namespace endurancehub
