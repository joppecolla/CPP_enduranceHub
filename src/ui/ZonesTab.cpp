#include "ui/ZonesTab.h"

#include <QColor>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <stdexcept>

namespace endurancehub {

namespace {
QColor colorForZone(std::uint8_t zoneNumber) {
    switch (zoneNumber) {
    case 1: return QColor("#16302b");
    case 2: return QColor("#153243");
    case 3: return QColor("#2c2a19");
    case 4: return QColor("#3a2318");
    case 5: return QColor("#3b1822");
    default: return QColor("#111622");
    }
}
} // namespace

ZonesTab::ZonesTab(QWidget* parent)
    : QWidget(parent),
    threshold_(new QTimeEdit(QTime(0, 4, 30))),
    table_(new QTableWidget(0, 4)) {
    threshold_->setDisplayFormat("m:ss");
    threshold_->setMinimumWidth(90);

    table_->setHorizontalHeaderLabels({"Zone", "Name", "Fastest (min/km)", "Slowest (min/km)"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    auto* summaryCard = new QFrame;
    summaryCard->setStyleSheet(
        "QFrame { background-color: #1b2230; border: 1px solid #263042; border-radius: 8px; padding: 10px; }");
    auto* top = new QHBoxLayout(summaryCard);
    auto* paceLabel = new QLabel("Threshold pace (min/km):");
    paceLabel->setStyleSheet("font-weight: bold; color: #93c5fd; border: none;");
    auto* hintLabel = new QLabel("Zones scale automatically from your LT2 threshold pace");
    hintLabel->setStyleSheet("color: #94a3b8; border: none;");

    top->addWidget(paceLabel);
    top->addWidget(threshold_);
    top->addSpacing(12);
    top->addWidget(hintLabel);
    top->addStretch();

    auto* layout = new QVBoxLayout;
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(12);
    layout->addWidget(summaryCard);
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
        table_->setRowCount(0);
        return;
    }

    const std::vector<Zone> zones = calculator_.zones();
    table_->setRowCount(static_cast<int>(zones.size()));
    for (int row = 0; row < static_cast<int>(zones.size()); ++row) {
        const Zone& z = zones[static_cast<std::size_t>(row)];
        const QColor bg = colorForZone(z.number);

        auto* c0 = new QTableWidgetItem(QString("Z%1").arg(z.number));
        auto* c1 = new QTableWidgetItem(QString::fromStdString(z.name));
        auto* c2 = new QTableWidgetItem(QString::fromStdString(ZoneCalculator::formatPace(z.fastestSecPerKm)));
        auto* c3 = new QTableWidgetItem(QString::fromStdString(ZoneCalculator::formatPace(z.slowestSecPerKm)));

        QTableWidgetItem* items[] = {c0, c1, c2, c3};
        for (QTableWidgetItem* item : items) {
            item->setBackground(bg);
            item->setForeground(QColor("#f1f5f9"));
        }
        c0->setTextAlignment(Qt::AlignCenter);
        c2->setTextAlignment(Qt::AlignCenter);
        c3->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, c0);
        table_->setItem(row, 1, c1);
        table_->setItem(row, 2, c2);
        table_->setItem(row, 3, c3);
    }
    emit thresholdPaceChanged(seconds);
}

} // namespace endurancehub