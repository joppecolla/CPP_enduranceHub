#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSpinBox;

namespace endurancehub {

class PsocLink;

// Kaart "PSoC-bord" in Hardware & Sync: poort kiezen, verbinden, een testscore sturen en zien wat het bord terugmeldt.
class PsocPanel : public QWidget {
    Q_OBJECT

public:
    explicit PsocPanel(QWidget* parent = nullptr);

    PsocLink* link() const { return link_; }

private slots:
    void refreshPorts();
    void onConnectClicked();
    void onSendTest();

private:
    void updateState();

    PsocLink* link_;
    QComboBox* portCombo_;
    QPushButton* refreshBtn_;
    QPushButton* connectBtn_;
    QSpinBox* testScoreSpin_;
    QPushButton* testBtn_;
    QLabel* statusLbl_;
    QLabel* eventLbl_;
};

} // namespace endurancehub
