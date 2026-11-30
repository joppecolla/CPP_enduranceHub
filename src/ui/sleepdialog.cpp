#pragma once
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>

class SleepDialog : public QDialog {
    Q_OBJECT
public:
    explicit SleepDialog(QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle("Ochtend check-in • Slaapscore");
        setModal(true);
        setFixedWidth(340);
        setStyleSheet(R"(
            QDialog { background-color: #ffffff; border-radius: 12px; }
            QLabel { color: #1f2328; font-family: 'Segoe UI'; }
            QSpinBox, QLineEdit {
                padding: 8px; border: 1px solid #d0d7de; border-radius: 8px;
                font-size: 14px; background: #f6f8fa;
            }
            QPushButton {
                background-color: #0b6efd; color: white; border: none;
                border-radius: 8px; padding: 10px; font-weight: bold; font-size: 14px;
            }
            QPushButton:hover { background-color: #0958cc; }
        )");

        auto *layout = new QVBoxLayout(this);
        layout->setSpacing(12);
        layout->setContentsMargins(20, 20, 20, 20);

        auto *title = new QLabel("Slaapscore van vandaag");
        title->setStyleSheet("font-size: 17px; font-weight: bold;");
        layout->addWidget(title);

        auto *sub = new QLabel("Wordt vastgezet tot morgen en opgeslagen voor je weekgrafiek.");
        sub->setWordWrap(true);
        sub->setStyleSheet("color: #656d76; font-size: 12px;");
        layout->addWidget(sub);

        layout->addWidget(new QLabel("Slaapscore (0 - 100):"));
        scoreSpin = new QSpinBox();
        scoreSpin->setRange(0, 100);
        scoreSpin->setValue(76);
        layout->addWidget(scoreSpin);

        layout->addWidget(new QLabel("Tijdsduur (bv. 7u 17m):"));
        durationEdit = new QLineEdit("7u 30m");
        layout->addWidget(durationEdit);

        auto *saveBtn = new QPushButton("Opslaan & vastzetten");
        connect(saveBtn, &QPushButton::clicked, this, &QDialog::accept);
        layout->addWidget(saveBtn);
    }

    int score() const { return scoreSpin->value(); }
    QString duration() const { return durationEdit->text().trimmed(); }

private:
    QSpinBox *scoreSpin;
    QLineEdit *durationEdit;
};