#include "ui/BuildWeatherTab.h"
#include <QVBoxLayout>
#include <QLabel>

namespace endurancehub {

BuildWeatherTab::BuildWeatherTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Trainingsopbouw & Weer"));
    layout->addStretch();
}

}