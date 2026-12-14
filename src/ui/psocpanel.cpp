#include "ui/psocpanel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "engines/PsocLink.h"
#include "ui/garminUiHelper.h"

namespace endurancehub {

PsocPanel::PsocPanel(QWidget* parent)
    : QWidget(parent),
      link_(new PsocLink(this)),
      portCombo_(GarminUiHelper::makeComboBox({}, 160)),
      refreshBtn_(GarminUiHelper::makeSecondaryButton("Poorten vernieuwen")),
      connectBtn_(GarminUiHelper::makePrimaryButton("Verbinden")),
      testScoreSpin_(GarminUiHelper::makeSpinBox(0, 100, 82, "", 90)),
      testBtn_(GarminUiHelper::makeSecondaryButton("Stuur testscore")),
      statusLbl_(new QLabel),
      eventLbl_(new QLabel("Nog niets ontvangen van het bord")) {
    eventLbl_->setProperty("mutedText", true);

    auto* portRow = new QHBoxLayout;
    portRow->setSpacing(10);
    portRow->addWidget(GarminUiHelper::makeSectionLabel("Poort:"));
    portRow->addWidget(portCombo_);
    portRow->addWidget(refreshBtn_);
    portRow->addWidget(connectBtn_);
    portRow->addStretch();

    auto* testRow = new QHBoxLayout;
    testRow->setSpacing(10);
    testRow->addWidget(GarminUiHelper::makeSectionLabel("Testscore:"));
    testRow->addWidget(testScoreSpin_);
    testRow->addWidget(testBtn_);
    testRow->addStretch();

    auto* content = new QVBoxLayout;
    content->setSpacing(10);
    content->addLayout(portRow);
    content->addLayout(testRow);
    content->addWidget(statusLbl_);
    content->addWidget(eventLbl_);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(GarminUiHelper::makeCard("PSoC-bord (UART via USB)", content));

    // Vereiste 52: useful usage of signals/slots
    // PsocLink zendt signals uit als het bord iets terugstuurt (ACK, knopdruk, logregel) of de verbinding
    // verandert; dit paneel is enkel een luisteraar en toont ze. PsocLink kent het paneel niet.
    connect(refreshBtn_, &QPushButton::clicked, this, &PsocPanel::refreshPorts);
    connect(connectBtn_, &QPushButton::clicked, this, &PsocPanel::onConnectClicked);
    connect(testBtn_, &QPushButton::clicked, this, &PsocPanel::onSendTest);
    connect(link_, &PsocLink::connectionChanged, this, [this](bool) { updateState(); });
    connect(link_, &PsocLink::errorOccurred, this, [this](const QString& message) {
        GarminUiHelper::setStatus(statusLbl_, message, true);
        updateState();
    });
    connect(link_, &PsocLink::acknowledged, this, [this](int score) {
        eventLbl_->setText(QString("Bord bevestigde score %1").arg(score));
    });
    connect(link_, &PsocLink::buttonPressed, this, [this]() {
        eventLbl_->setText("Knop op het bord ingedrukt");
    });
    connect(link_, &PsocLink::logReceived, this, [this](const QString& text) {
        eventLbl_->setText("Bord: " + text);
    });

    refreshPorts();
    updateState();
}

void PsocPanel::refreshPorts() {
    const QString current = portCombo_->currentText();
    portCombo_->clear();
    portCombo_->addItems(PsocLink::availablePorts());
    const int index = portCombo_->findText(current);
    if (index >= 0) portCombo_->setCurrentIndex(index);
    updateState();
}

void PsocPanel::onConnectClicked() {
    if (link_->isOpen()) {
        link_->close();
    } else if (!portCombo_->currentText().isEmpty()) {
        link_->open(portCombo_->currentText());
    }
    updateState();
}

void PsocPanel::onSendTest() {
    link_->sendReadiness(testScoreSpin_->value());
}

void PsocPanel::updateState() {
    const bool supported = PsocLink::isSupported();
    const bool open = link_->isOpen();

    portCombo_->setEnabled(supported && !open);
    refreshBtn_->setEnabled(supported && !open);
    connectBtn_->setEnabled(supported && (open || portCombo_->count() > 0));
    connectBtn_->setText(open ? "Verbinding verbreken" : "Verbinden");
    testScoreSpin_->setEnabled(open);
    testBtn_->setEnabled(open);

    if (!supported) {
        GarminUiHelper::setStatus(statusLbl_,
            "Deze versie van de app is gebouwd zonder Qt Serial Port, dus er is geen bordkoppeling. "
            "Installeer de module Qt Serial Port en bouw opnieuw.", true);
    } else if (open) {
        GarminUiHelper::setStatus(statusLbl_, "Verbonden met " + link_->portName() +
            ". De gereedheidsscore van de Start-tab wordt automatisch naar het bord gestuurd.");
    } else if (portCombo_->count() == 0) {
        GarminUiHelper::setStatus(statusLbl_, "Geen poort gevonden. Sluit het bord aan en klik op Poorten vernieuwen.");
    } else {
        GarminUiHelper::setStatus(statusLbl_, "Niet verbonden. Kies de poort van het bord en klik op Verbinden.");
    }
}

} // namespace endurancehub
