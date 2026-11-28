#include "ui/RoutesJournalTab.h"
#include <QVBoxLayout>
#include <QLabel>

namespace endurancehub {

RoutesJournalTab::RoutesJournalTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Routes & Trainingsdagboek"));
    layout->addStretch();
}

}