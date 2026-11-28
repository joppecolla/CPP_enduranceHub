#include "ui/GearPrTab.h"
#include <QVBoxLayout>
#include <QLabel>

namespace endurancehub {

GearPrTab::GearPrTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Uitrusting & Persoonlijke Records"));
    layout->addStretch();
}

}