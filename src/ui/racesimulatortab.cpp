#include "ui/RaceSimulatorTab.h"

#include <QLabel>
#include <QVBoxLayout>

namespace endurancehub {

RaceSimulatorTab::RaceSimulatorTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* title = new QLabel("Wedstrijdsimulator");
    title->setStyleSheet(
        "font-size: 24px;"
        "font-weight: 700;"
    );

    auto* description = new QLabel(
        "Hier komt de wedstrijdsimulator."
    );

    layout->addWidget(title);
    layout->addWidget(description);
    layout->addStretch();
}

}