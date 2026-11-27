#include "ui/ZonesTab.h"

#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <stdexcept>

namespace endurancehub {

ZonesTab::ZonesTab(QWidget* parent)
    : QWidget(parent),
      threshold_(new QTimeEdit(QTime(0, 4, 30))),
      table_(new QTableWidget(0, 4)) {
    threshold_->setDisplayFormat("m:ss");

    table_->setHorizontalHeaderLabels({"Zone", "Name", "Fastest (min/km)", "Slowest (min/km)"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel("Threshold pace (min/km):"));
    top->addWidget(threshold_);
    top->addStretch();

    auto* layout = new QVBoxLayout;
    layout->addLayout(top);
    layout->addWidget(table_);
    setLayout(layout);

    connect(threshold_, &QTimeEdit::timeChanged, this, &ZonesTab::refresh);
    refresh();
}

void ZonesTab::refresh() {
    const QTime t = threshold_->time();
    const double seconds = t.minute() * 60 + t.second();

    try {
        calculator_.setThresholdPace(seconds);
    } catch (const std::invalid_argument&) {
        table_->setRowCount(0);  // invalid pace: show nothing instead of wrong data
        return;
    }

    const std::vector<Zone> zones = calculator_.zones();
    table_->setRowCount(static_cast<int>(zones.size()));
    for (int row = 0; row < static_cast<int>(zones.size()); ++row) {
        const Zone& z = zones[static_cast<std::size_t>(row)];
        table_->setItem(row, 0, new QTableWidgetItem(QString("Z%1").arg(z.number)));
        table_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(z.name)));
        table_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(ZoneCalculator::formatPace(z.fastestSecPerKm))));
        table_->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(ZoneCalculator::formatPace(z.slowestSecPerKm))));
    }
    emit thresholdPaceChanged(seconds);
}

} // namespace endurancehub
