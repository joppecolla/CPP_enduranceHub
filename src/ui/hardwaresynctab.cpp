#include "ui/HardwareSyncTab.h"
#include <QVBoxLayout>
#include <QLabel>

namespace endurancehub {

HardwareSyncTab::HardwareSyncTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Hardware & Synchronisatie"));
    layout->addStretch();
}

}