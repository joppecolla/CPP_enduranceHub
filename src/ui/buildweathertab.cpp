#include "ui/BuildWeatherTab.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace endurancehub {

namespace {

QFrame* makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("class", "card");
    card->setStyleSheet(
        "QFrame.card { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("class", "cardTitle");
    title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b; letter-spacing: 0.5px;");
    outer->addWidget(title);
    outer->addLayout(contentLayout);
    return card;
}

QLineEdit* makeCleanLineEdit(const QString& placeholder, int minW = 140) {
    auto* le = new QLineEdit;
    le->setPlaceholderText(placeholder);
    le->setMinimumHeight(36);
    le->setMinimumWidth(minW);
    le->setStyleSheet(
        "QLineEdit { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 12px; font-size: 13px; }"
        "QLineEdit:hover { border-color: #007cc3; }"
        "QLineEdit:focus { border-color: #007cc3; }");
    return le;
}

QComboBox* makeCleanCombo(const QStringList& items) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setMinimumWidth(145);
    cb->setCursor(Qt::PointingHandCursor);
    cb->setStyleSheet(
        "QComboBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 32px 6px 12px; font-size: 13px; }"
        "QComboBox:hover { border-color: #007cc3; }"
        "QComboBox::drop-down { border: none; width: 28px; background: transparent; }"
        "QComboBox::down-arrow { width: 0px; height: 0px; border-left: 5px solid transparent; "
        "border-right: 5px solid transparent; border-top: 6px solid #475569; margin-right: 10px; }");
    return cb;
}

void styleCleanSpinBox(QAbstractSpinBox* sb, int minW = 100) {
    sb->setMinimumHeight(36);
    sb->setMinimumWidth(minW);
    sb->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    sb->setStyleSheet(
        "QAbstractSpinBox { background-color: #ffffff; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 34px 6px 12px; font-size: 13px; }"
        "QAbstractSpinBox:hover { border-color: #007cc3; }"
        "QAbstractSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; border-bottom: 1px solid #e2e8f0; "
        "border-top-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::up-button:hover { background-color: #e0f2fe; }"
        "QAbstractSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; "
        "width: 28px; height: 17px; border-left: 1px solid #e2e8f0; "
        "border-bottom-right-radius: 6px; background-color: #f8fafc; }"
        "QAbstractSpinBox::down-button:hover { background-color: #e0f2fe; }");
}

QPushButton* makePrimaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    btn->setStyleSheet(
        "QPushButton { background-color: #007cc3; color: #ffffff; border: 1px solid #007cc3; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { background-color: #0066a1; border-color: #0066a1; }");
    return btn;
}

QPushButton* makeSecondaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    btn->setStyleSheet(
        "QPushButton { background-color: #f8fafc; color: #334155; border: 1px solid #cbd5e1; "
        "border-radius: 6px; padding: 6px 14px; font-weight: 600; font-size: 12px; }"
        "QPushButton:hover { border-color: #007cc3; color: #007cc3; }");
    return btn;
}

} // namespace

BuildWeatherChartWidget::BuildWeatherChartWidget(QWidget* parent)
    : QWidget(parent) {
    setMinimumHeight(290);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BuildWeatherChartWidget::setWeeks(const std::vector<TrainingWeekPlan>& weeks) {
    weeks_ = weeks;
    update();
}

void BuildWeatherChartWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF fullRect = rect();
    p.fillRect(fullRect, QColor("#ffffff"));

    const int leftMargin = 46;
    const int rightMargin = 42;
    const int topMargin = 34;
    const int bottomMargin = 44;

    const QRectF plotRect(
        leftMargin,
        topMargin,
        std::max(60.0, fullRect.width() - leftMargin - rightMargin),
        std::max(80.0, fullRect.height() - topMargin - bottomMargin));

    QFont legendFont = font();
    legendFont.setPointSize(9);
    p.setFont(legendFont);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#cbd5e1"));
    p.drawRoundedRect(QRectF(leftMargin, 8, 12, 12), 3, 3);
    p.setPen(QColor("#475569"));
    p.drawText(QRectF(leftMargin + 18, 5, 95, 18), Qt::AlignVCenter, "Gepland (km)");

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#007cc3"));
    p.drawRoundedRect(QRectF(leftMargin + 120, 8, 12, 12), 3, 3);
    p.setPen(QColor("#475569"));
    p.drawText(QRectF(leftMargin + 138, 5, 95, 18), Qt::AlignVCenter, "Gelopen (km)");

    p.setPen(QPen(QColor("#d97706"), 2.2));
    p.drawLine(QPointF(leftMargin + 240, 14), QPointF(leftMargin + 258, 14));
    p.setPen(QColor("#475569"));
    p.drawText(QRectF(leftMargin + 264, 5, 110, 18), Qt::AlignVCenter, "Temperatuur (°C)");

    if (weeks_.empty()) {
        p.setPen(QColor("#64748b"));
        p.drawText(plotRect, Qt::AlignCenter, "Voeg een trainingsweek toe om de grafiek te tonen.");
        return;
    }

    double maxKm = 20.0;
    double minTemp = 0.0;
    double maxTemp = 25.0;
    for (const auto& w : weeks_) {
        maxKm = std::max({maxKm, w.plannedKm, w.completedKm});
        minTemp = std::min(minTemp, w.temperatureC - 2.0);
        maxTemp = std::max(maxTemp, w.temperatureC + 2.0);
    }
    maxKm = std::ceil(maxKm / 10.0) * 10.0;
    if (maxTemp - minTemp < 5.0) {
        maxTemp = minTemp + 5.0;
    }

    const int gridSteps = 4;
    for (int i = 0; i <= gridSteps; ++i) {
        const double ratio = static_cast<double>(i) / gridSteps;
        const double y = plotRect.bottom() - ratio * plotRect.height();

        p.setPen(QPen(QColor("#f1f5f9"), 1.0));
        p.drawLine(QPointF(plotRect.left(), y), QPointF(plotRect.right(), y));

        const int kmTick = static_cast<int>(std::lround(ratio * maxKm));
        p.setPen(QColor("#64748b"));
        p.drawText(QRectF(0, y - 9, leftMargin - 6, 18), Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1 km").arg(kmTick));

        const double tempTick = minTemp + ratio * (maxTemp - minTemp);
        p.drawText(QRectF(plotRect.right() + 6, y - 9, rightMargin - 6, 18),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString("%1°").arg(static_cast<int>(std::lround(tempTick))));
    }

    p.setPen(QPen(QColor("#cbd5e1"), 1.0));
    p.drawLine(QPointF(plotRect.left(), plotRect.bottom()), QPointF(plotRect.right(), plotRect.bottom()));

    const int n = static_cast<int>(weeks_.size());
    const double slotWidth = plotRect.width() / std::max(1, n);
    const double barWidth = std::clamp(slotWidth * 0.28, 10.0, 28.0);

    QPainterPath tempPath;
    std::vector<QPointF> tempPoints;
    tempPoints.reserve(weeks_.size());

    for (int i = 0; i < n; ++i) {
        const auto& w = weeks_[static_cast<std::size_t>(i)];
        const double centerX = plotRect.left() + slotWidth * (i + 0.5);

        const double plannedH = (std::max(0.0, w.plannedKm) / maxKm) * plotRect.height();
        const double completedH = (std::max(0.0, w.completedKm) / maxKm) * plotRect.height();

        const QRectF plannedRect(centerX - barWidth - 2.0,
                                 plotRect.bottom() - plannedH,
                                 barWidth,
                                 plannedH);
        const QRectF completedRect(centerX + 2.0,
                                   plotRect.bottom() - completedH,
                                   barWidth,
                                   completedH);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#cbd5e1"));
        p.drawRoundedRect(plannedRect, 4, 4);

        p.setBrush(QColor("#007cc3"));
        p.drawRoundedRect(completedRect, 4, 4);

        const double tempRatio = (w.temperatureC - minTemp) / (maxTemp - minTemp);
        const double tempY = plotRect.bottom() - std::clamp(tempRatio, 0.0, 1.0) * plotRect.height();
        const QPointF pt(centerX, tempY);
        tempPoints.push_back(pt);
        if (i == 0) {
            tempPath.moveTo(pt);
        } else {
            tempPath.lineTo(pt);
        }

        QString shortLabel = w.weekLabel.section("•", 0, 0).trimmed();
        if (shortLabel.isEmpty()) {
            shortLabel = w.weekLabel.left(10);
        }
        p.setPen(QColor("#334155"));
        p.drawText(QRectF(centerX - slotWidth * 0.48, plotRect.bottom() + 6, slotWidth * 0.96, 18),
                   Qt::AlignCenter, shortLabel);

        p.setPen(QColor("#94a3b8"));
        p.drawText(QRectF(centerX - slotWidth * 0.48, plotRect.bottom() + 22, slotWidth * 0.96, 16),
                   Qt::AlignCenter, QString("%1 km/u").arg(static_cast<int>(std::lround(w.windKmh))));
    }

    if (tempPoints.size() >= 2) {
        p.setPen(QPen(QColor("#d97706"), 2.2));
        p.setBrush(Qt::NoBrush);
        p.drawPath(tempPath);
    }

    for (const QPointF& pt : tempPoints) {
        p.setPen(QPen(QColor("#ffffff"), 2.0));
        p.setBrush(QColor("#d97706"));
        p.drawEllipse(pt, 4.5, 4.5);
    }
}

BuildWeatherTab::BuildWeatherTab(QWidget* parent)
    : QWidget(parent),
    totalVolumeVal_(new QLabel),
    avgWeatherVal_(new QLabel),
    paceHrVal_(new QLabel),
    toughestWeekBadge_(new QLabel),
    adviceLbl_(new QLabel),
    weekList_(new QListWidget),
    weekLabelEdit_(makeCleanLineEdit("Bijv. Week 7 • Opbouw", 160)),
    focusCombo_(makeCleanCombo({"Rustige opbouw", "Aeroob volume", "Drempel & tempo", "Herstelweek", "Wedstrijdspecifiek", "Taper"})),
    plannedKmSpin_(new QDoubleSpinBox),
    completedKmSpin_(new QDoubleSpinBox),
    tempSpin_(new QDoubleSpinBox),
    windSpin_(new QDoubleSpinBox),
    weatherCombo_(makeCleanCombo({"Droog", "Winderig", "Regen", "Warm / zonnig", "Koud / fris"})),
    paceMinSpin_(new QSpinBox),
    paceSecSpin_(new QSpinBox),
    targetHrSpin_(new QSpinBox),
    applyWeekBtn_(makePrimaryButton("Week opslaan / toevoegen")),
    deleteWeekBtn_(makeSecondaryButton("Verwijderen")),
    saveFileBtn_(makePrimaryButton("Opslaan in data/")),
    reloadFileBtn_(makeSecondaryButton("Opnieuw laden")),
    statusLbl_(new QLabel),
    chartWidget_(new BuildWeatherChartWidget) {
    totalVolumeVal_->setStyleSheet("font-size: 22px; font-weight: 700; color: #0f172a;");
    avgWeatherVal_->setStyleSheet("font-size: 22px; font-weight: 700; color: #007cc3;");
    paceHrVal_->setStyleSheet("font-size: 20px; font-weight: 700; color: #0f172a;");
    toughestWeekBadge_->setStyleSheet(
        "QLabel { background-color: #f8fafc; color: #334155; border: 1px solid #cbd5e1; "
        "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }");
    adviceLbl_->setWordWrap(true);
    adviceLbl_->setStyleSheet("font-size: 12px; color: #64748b;");

    weekList_->setMinimumHeight(155);
    weekList_->setStyleSheet(
        "QListWidget { background-color: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; "
        "padding: 4px; font-size: 13px; color: #0f172a; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 6px; }"
        "QListWidget::item:selected { background-color: #e0f2fe; color: #0f172a; font-weight: 600; }");

    plannedKmSpin_->setRange(0.0, 300.0);
    plannedKmSpin_->setDecimals(1);
    plannedKmSpin_->setSingleStep(2.0);
    plannedKmSpin_->setValue(45.0);
    plannedKmSpin_->setSuffix(" km gepland");
    styleCleanSpinBox(plannedKmSpin_, 135);

    completedKmSpin_->setRange(0.0, 300.0);
    completedKmSpin_->setDecimals(1);
    completedKmSpin_->setSingleStep(2.0);
    completedKmSpin_->setValue(42.0);
    completedKmSpin_->setSuffix(" km gelopen");
    styleCleanSpinBox(completedKmSpin_, 135);

    tempSpin_->setRange(-15.0, 42.0);
    tempSpin_->setDecimals(1);
    tempSpin_->setSingleStep(1.0);
    tempSpin_->setValue(12.0);
    tempSpin_->setSuffix(" °C");
    styleCleanSpinBox(tempSpin_, 105);

    windSpin_->setRange(0.0, 80.0);
    windSpin_->setDecimals(0);
    windSpin_->setSingleStep(2.0);
    windSpin_->setValue(14.0);
    windSpin_->setSuffix(" km/u");
    styleCleanSpinBox(windSpin_, 105);

    paceMinSpin_->setRange(2, 12);
    paceMinSpin_->setValue(4);
    paceMinSpin_->setSuffix(" min");
    styleCleanSpinBox(paceMinSpin_, 85);

    paceSecSpin_->setRange(0, 59);
    paceSecSpin_->setValue(55);
    paceSecSpin_->setSuffix(" s");
    styleCleanSpinBox(paceSecSpin_, 85);

    targetHrSpin_->setRange(90, 210);
    targetHrSpin_->setValue(150);
    targetHrSpin_->setSuffix(" bpm");
    styleCleanSpinBox(targetHrSpin_, 95);

    auto* volCol = new QVBoxLayout;
    volCol->setSpacing(2);
    auto* volTitle = new QLabel("Totaal gelopen / gepland");
    volTitle->setStyleSheet("font-size: 11px; color: #64748b; font-weight: 600;");
    volCol->addWidget(volTitle);
    volCol->addWidget(totalVolumeVal_);

    auto* weatherCol = new QVBoxLayout;
    weatherCol->setSpacing(2);
    auto* weatherTitle = new QLabel("Gemiddeld weer (temp / wind)");
    weatherTitle->setStyleSheet("font-size: 11px; color: #64748b; font-weight: 600;");
    weatherCol->addWidget(weatherTitle);
    weatherCol->addWidget(avgWeatherVal_);

    auto* paceHrCol = new QVBoxLayout;
    paceHrCol->setSpacing(2);
    auto* paceHrTitle = new QLabel("Aangepast tempo & hartslag");
    paceHrTitle->setStyleSheet("font-size: 11px; color: #64748b; font-weight: 600;");
    paceHrCol->addWidget(paceHrTitle);
    paceHrCol->addWidget(paceHrVal_);

    auto* topSummaryRow = new QHBoxLayout;
    topSummaryRow->setSpacing(24);
    topSummaryRow->addLayout(volCol);
    topSummaryRow->addLayout(weatherCol);
    topSummaryRow->addLayout(paceHrCol);
    topSummaryRow->addStretch();
    topSummaryRow->addWidget(toughestWeekBadge_, 0, Qt::AlignVCenter);

    auto* summaryLayout = new QVBoxLayout;
    summaryLayout->setSpacing(8);
    summaryLayout->addLayout(topSummaryRow);
    summaryLayout->addWidget(adviceLbl_);
    QFrame* summaryCard = makeCard("Overzicht trainingsblok, weer & tempo/hartslag", summaryLayout);

    auto* formGrid = new QGridLayout;
    formGrid->setHorizontalSpacing(8);
    formGrid->setVerticalSpacing(8);

    formGrid->addWidget(new QLabel("Week:"), 0, 0);
    formGrid->addWidget(weekLabelEdit_, 0, 1);
    formGrid->addWidget(focusCombo_, 0, 2);

    formGrid->addWidget(new QLabel("Volume:"), 1, 0);
    formGrid->addWidget(plannedKmSpin_, 1, 1);
    formGrid->addWidget(completedKmSpin_, 1, 2);

    formGrid->addWidget(new QLabel("Weer:"), 2, 0);
    formGrid->addWidget(tempSpin_, 2, 1);
    formGrid->addWidget(windSpin_, 2, 2);

    formGrid->addWidget(new QLabel("Conditie:"), 3, 0);
    formGrid->addWidget(weatherCombo_, 3, 1);
    formGrid->addWidget(targetHrSpin_, 3, 2);

    auto* pacePair = new QHBoxLayout;
    pacePair->setSpacing(6);
    pacePair->addWidget(paceMinSpin_);
    pacePair->addWidget(paceSecSpin_);

    formGrid->addWidget(new QLabel("Basistempo:"), 4, 0);
    formGrid->addLayout(pacePair, 4, 1, 1, 2);

    auto* weekBtnRow = new QHBoxLayout;
    weekBtnRow->setSpacing(8);
    weekBtnRow->addWidget(applyWeekBtn_);
    weekBtnRow->addWidget(deleteWeekBtn_);
    weekBtnRow->addStretch();

    auto* leftLayout = new QVBoxLayout;
    leftLayout->setSpacing(12);
    leftLayout->addWidget(weekList_);
    leftLayout->addLayout(formGrid);
    leftLayout->addLayout(weekBtnRow);
    QFrame* weeksCard = makeCard("Weekopbouw, weer & tempo/hartslag", leftLayout);

    auto* chartSub = new QLabel("Vergelijking geplande vs. gelopen kilometers met gemiddelde weektemperatuur.");
    chartSub->setWordWrap(true);
    chartSub->setStyleSheet("font-size: 12px; color: #64748b;");

    auto* rightLayout = new QVBoxLayout;
    rightLayout->setSpacing(10);
    rightLayout->addWidget(chartSub);
    rightLayout->addWidget(chartWidget_, 1);
    QFrame* chartCard = makeCard("Belasting & temperatuur per week", rightLayout);

    auto* footerRow = new QHBoxLayout;
    footerRow->setSpacing(10);
    footerRow->addWidget(saveFileBtn_);
    footerRow->addWidget(reloadFileBtn_);
    footerRow->addWidget(statusLbl_, 1);

    auto* scrollContainer = new QWidget;
    auto* mainLayout = new QVBoxLayout(scrollContainer);
    mainLayout->setContentsMargins(20, 20, 20, 24);
    mainLayout->setSpacing(18);

    auto* middleRow = new QHBoxLayout;
    middleRow->setSpacing(18);
    middleRow->addWidget(weeksCard, 1);
    middleRow->addWidget(chartCard, 1);

    mainLayout->addWidget(summaryCard);
    mainLayout->addLayout(middleRow);
    mainLayout->addLayout(footerRow);
    mainLayout->addStretch();

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContainer);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(scrollArea);

    connect(weekList_, &QListWidget::currentRowChanged, this, &BuildWeatherTab::onWeekSelected);
    connect(applyWeekBtn_, &QPushButton::clicked, this, &BuildWeatherTab::onSaveOrAddWeek);
    connect(deleteWeekBtn_, &QPushButton::clicked, this, &BuildWeatherTab::onDeleteSelectedWeek);
    connect(saveFileBtn_, &QPushButton::clicked, this, &BuildWeatherTab::onSaveToFile);
    connect(reloadFileBtn_, &QPushButton::clicked, this, &BuildWeatherTab::onReloadFromFile);

    const QString path = BuildWeatherStorage::projectDataFilePath();
    try {
        weeks_ = BuildWeatherStorage::loadFromFile(path);
        if (weeks_.empty()) {
            weeks_ = BuildWeatherEngine::defaultSeedWeeks();
            BuildWeatherStorage::saveToFile(path, weeks_);
        }
        setStatusMessage("Geladen uit " + path);
    } catch (const BuildWeatherException&) {
        weeks_ = BuildWeatherEngine::defaultSeedWeeks();
        try {
            BuildWeatherStorage::saveToFile(path, weeks_);
            setStatusMessage("Standaard opbouw aangemaakt in " + path);
        } catch (const BuildWeatherException&) {
            setStatusMessage("Standaard opbouw geladen.");
        }
    }

    refreshUi();
    if (!weeks_.empty()) {
        weekList_->setCurrentRow(0);
    }
}

void BuildWeatherTab::onWeekSelected(int row) {
    if (row < 0 || static_cast<std::size_t>(row) >= weeks_.size()) {
        return;
    }
    const auto& w = weeks_[static_cast<std::size_t>(row)];
    weekLabelEdit_->setText(w.weekLabel);
    const int focusIdx = focusCombo_->findText(w.focusType);
    if (focusIdx >= 0) {
        focusCombo_->setCurrentIndex(focusIdx);
    }
    plannedKmSpin_->setValue(w.plannedKm);
    completedKmSpin_->setValue(w.completedKm);
    tempSpin_->setValue(w.temperatureC);
    windSpin_->setValue(w.windKmh);
    const int weatherIdx = weatherCombo_->findText(w.weatherCondition);
    if (weatherIdx >= 0) {
        weatherCombo_->setCurrentIndex(weatherIdx);
    }
    paceMinSpin_->setValue(w.basePaceSecPerKm / 60);
    paceSecSpin_->setValue(w.basePaceSecPerKm % 60);
    targetHrSpin_->setValue(w.targetHrBpm);

    adviceLbl_->setText(
        QString("%1  •  Geselecteerde week: %2 /km (%3%4 s/km) en %5 bpm (%6%7 bpm)")
            .arg(w.weatherAdjustmentAdvice())
            .arg(BuildWeatherEngine::formatPaceSecPerKm(w.adjustedPaceSecPerKm()))
            .arg(w.paceDeltaSecPerKm() >= 0 ? "+" : "")
            .arg(w.paceDeltaSecPerKm())
            .arg(w.expectedHrAtBasePace())
            .arg(w.hrDeltaBpm() >= 0 ? "+" : "")
            .arg(w.hrDeltaBpm()));
}

void BuildWeatherTab::onSaveOrAddWeek() {
    const QString label = weekLabelEdit_->text().trimmed();
    if (label.isEmpty()) {
        setStatusMessage("Vul eerst een weeknaam in (bijv. Week 7 • Opbouw).", true);
        return;
    }

    TrainingWeekPlan plan;
    plan.weekLabel = label;
    plan.focusType = focusCombo_->currentText();
    plan.plannedKm = plannedKmSpin_->value();
    plan.completedKm = completedKmSpin_->value();
    plan.temperatureC = tempSpin_->value();
    plan.windKmh = windSpin_->value();
    plan.weatherCondition = weatherCombo_->currentText();
    plan.basePaceSecPerKm = paceMinSpin_->value() * 60 + paceSecSpin_->value();
    plan.targetHrBpm = targetHrSpin_->value();

    bool updated = false;
    for (auto& existing : weeks_) {
        if (existing.weekLabel.compare(label, Qt::CaseInsensitive) == 0) {
            existing = plan;
            updated = true;
            break;
        }
    }
    if (!updated) {
        weeks_.push_back(plan);
    }

    refreshUi();
    setStatusMessage(updated ? "Week bijgewerkt." : "Nieuwe trainingsweek toegevoegd.");
}

void BuildWeatherTab::onDeleteSelectedWeek() {
    const int row = weekList_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= weeks_.size()) {
        setStatusMessage("Selecteer eerst een week om te verwijderen.", true);
        return;
    }
    weeks_.erase(weeks_.begin() + row);
    refreshUi();
    setStatusMessage("Week verwijderd.");
}

void BuildWeatherTab::onSaveToFile() {
    try {
        const QString path = BuildWeatherStorage::projectDataFilePath();
        BuildWeatherStorage::saveToFile(path, weeks_);
        setStatusMessage("Opgeslagen in " + path);
    } catch (const BuildWeatherException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void BuildWeatherTab::onReloadFromFile() {
    try {
        const QString path = BuildWeatherStorage::projectDataFilePath();
        weeks_ = BuildWeatherStorage::loadFromFile(path);
        refreshUi();
        setStatusMessage("Opnieuw geladen uit " + path);
    } catch (const BuildWeatherException& ex) {
        setStatusMessage(QString::fromStdString(ex.what()), true);
    }
}

void BuildWeatherTab::refreshUi() {
    weekList_->clear();
    for (const auto& w : weeks_) {
        weekList_->addItem(w.summaryLine());
    }

    const BuildWeatherSummary s = BuildWeatherEngine::summarize(weeks_);
    totalVolumeVal_->setText(
        QString("%1 / %2 km")
            .arg(s.totalCompletedKm, 0, 'f', 1)
            .arg(s.totalPlannedKm, 0, 'f', 1));

    avgWeatherVal_->setText(
        QString("%1 °C  •  %2 km/u")
            .arg(s.avgTemperatureC, 0, 'f', 1)
            .arg(s.avgWindKmh, 0, 'f', 0));

    paceHrVal_->setText(
        QString("%1 /km  •  %2 bpm")
            .arg(BuildWeatherEngine::formatPaceSecPerKm(s.avgAdjustedPaceSecPerKm))
            .arg(s.avgExpectedHrBpm));

    toughestWeekBadge_->setText(QString("●  Zwaarste weersweek: %1").arg(s.toughestWeatherWeek));

    if (!weeks_.empty()) {
        const int idx = std::max(0, std::min(weekList_->currentRow(), static_cast<int>(weeks_.size()) - 1));
        adviceLbl_->setText(weeks_[static_cast<std::size_t>(idx)].weatherAdjustmentAdvice());
    } else {
        adviceLbl_->setText("Geen weken beschikbaar voor weersadvies.");
    }

    chartWidget_->setWeeks(weeks_);
}

void BuildWeatherTab::setStatusMessage(const QString& msg, bool isError) {
    statusLbl_->setText(msg);
    statusLbl_->setStyleSheet(
        isError
            ? "font-size: 12px; font-weight: 600; color: #b91c1c;"
            : "font-size: 12px; color: #64748b;");
}

} // namespace endurancehub