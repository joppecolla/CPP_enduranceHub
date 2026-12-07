#include "ui/GarminUiHelper.h"

#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

namespace endurancehub {

QString GarminUiHelper::appStyleSheet() {
    return R"(
        QWidget {
            font-family: "Segoe UI", "Inter", sans-serif;
            color: #0f172a;
        }
        QFrame#sidebar {
            background-color: #141414;
            border: none;
        }
        QWidget#rightArea {
            background-color: #f4f6f9;
        }
        QFrame#topBar {
            background-color: #ffffff;
            border-bottom: 1px solid #e2e8f0;
        }
        QWidget#scrollContainer {
            background-color: #f8fafc;
        }
        QScrollArea {
            background-color: #f8fafc;
            border: none;
        }
        QFrame[garminCard="true"] {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
        }
        QLabel[cardTitle="true"] {
            font-size: 11px;
            font-weight: 700;
            color: #64748b;
            letter-spacing: 0.5px;
        }
        QLabel[metricValue="true"] {
            font-size: 22px;
            font-weight: 700;
            color: #0f172a;
        }
        QLabel[metricAccent="true"] {
            font-size: 22px;
            font-weight: 700;
            color: #007cc3;
        }
        QLabel[mutedText="true"] {
            font-size: 12px;
            color: #64748b;
        }
        QPushButton[btnRole="primary"] {
            background-color: #007cc3;
            color: #ffffff;
            border: 1px solid #007cc3;
            border-radius: 6px;
            padding: 6px 14px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton[btnRole="primary"]:hover {
            background-color: #0066a1;
            border-color: #0066a1;
        }
        QPushButton[btnRole="primary"]:disabled {
            background-color: #94a3b8;
            border-color: #94a3b8;
        }
        QPushButton[btnRole="secondary"] {
            background-color: #f8fafc;
            color: #334155;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 14px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton[btnRole="secondary"]:hover {
            border-color: #007cc3;
            color: #007cc3;
        }
        QLineEdit {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 12px;
            font-size: 13px;
        }
        QLineEdit:hover, QLineEdit:focus {
            border-color: #007cc3;
        }
        QComboBox {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 32px 6px 12px;
            font-size: 13px;
        }
        QComboBox:hover {
            border-color: #007cc3;
        }
        QComboBox::drop-down {
            border: none;
            width: 28px;
            background: transparent;
        }
        QComboBox::down-arrow {
            width: 0px;
            height: 0px;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 6px solid #475569;
            margin-right: 10px;
        }
        QRadioButton {
            color: #0f172a;
            font-size: 12px;
            font-weight: 600;
            spacing: 6px;
        }
        QRadioButton::indicator {
            width: 15px;
            height: 15px;
            border-radius: 8px;
            border: 1.5px solid #cbd5e1;
            background-color: #ffffff;
        }
        QRadioButton::indicator:hover {
            border-color: #64748b;
        }
        QRadioButton::indicator:checked {
            width: 15px;
            height: 15px;
            border-radius: 8px;
            border: 1.5px solid #475569;
            background-color: qradialgradient(
                cx: 0.5, cy: 0.5, radius: 0.5,
                fx: 0.5, fy: 0.5,
                stop: 0.0 #334155,
                stop: 0.42 #334155,
                stop: 0.45 #ffffff,
                stop: 1.0 #ffffff
            );
        }
        QAbstractSpinBox {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 34px 6px 12px;
            font-size: 13px;
        }
        QAbstractSpinBox:hover {
            border-color: #007cc3;
        }
        QAbstractSpinBox::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 28px;
            height: 17px;
            border-left: 1px solid #e2e8f0;
            border-bottom: 1px solid #e2e8f0;
            border-top-right-radius: 6px;
            background-color: #f8fafc;
        }
        QAbstractSpinBox::up-button:hover {
            background-color: #e0f2fe;
        }
        QAbstractSpinBox::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
            width: 28px;
            height: 17px;
            border-left: 1px solid #e2e8f0;
            border-bottom-right-radius: 6px;
            background-color: #f8fafc;
        }
        QAbstractSpinBox::down-button:hover {
            background-color: #e0f2fe;
        }
        QListWidget {
            background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 8px;
            padding: 4px;
            font-size: 13px;
            color: #0f172a;
        }
        QListWidget::item {
            padding: 8px 10px;
            border-radius: 6px;
        }
        QTableWidget {
            background-color: #ffffff;
            color: #0f172a;
            gridline-color: #e2e8f0;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
        }
        QTableWidget::viewport {
            background-color: #ffffff;
        }
        QHeaderView::section {
            background-color: #f8fafc;
            color: #0f172a;
            font-weight: 700;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #e2e8f0;
        }
        QListWidget::item:selected {
            background-color: #e0f2fe;
            color: #0f172a;
            font-weight: 600;
        }
        QSlider::groove:horizontal {
            border: none;
            height: 6px;
            background: #e2e8f0;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: #007cc3;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #ffffff;
            border: 2px solid #007cc3;
            width: 16px;
            height: 16px;
            margin: -6px 0;
            border-radius: 9px;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            background: #cbd5e1;
            border-radius: 5px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: #94a3b8;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )";
}

QFrame* GarminUiHelper::makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("garminCard", true);
    card->setStyleSheet(
        "QFrame[garminCard=\"true\"] { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }");

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("cardTitle", true);
    title->setStyleSheet("font-size: 11px; font-weight: 700; color: #64748b; letter-spacing: 0.5px;");
    outer->addWidget(title);
    outer->addLayout(contentLayout);
    return card;
}

QFrame* GarminUiHelper::makeCard(const QString& titleText, QWidget* contentWidget) {
    auto* wrapper = new QVBoxLayout;
    wrapper->setContentsMargins(0, 0, 0, 0);
    wrapper->setSpacing(0);
    wrapper->addWidget(contentWidget);
    return makeCard(titleText, wrapper);
}

void GarminUiHelper::setupScrollableTab(QWidget* tabWidget, QLayout* mainContentLayout) {
    auto* scrollContainer = new QWidget;
    // Achtergrond via de centrale stylesheet (#scrollContainer). Een stylesheet zonder selector
    // hier zou ook alle kind-widgets grijs kleuren en kaarten/knoppen overschrijven.
    scrollContainer->setObjectName("scrollContainer");
    scrollContainer->setLayout(mainContentLayout);

    auto* scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidget(scrollContainer);

    auto* rootLayout = new QVBoxLayout(tabWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->addWidget(scrollArea);
}

QLabel* GarminUiHelper::makeSectionLabel(const QString& text, int minWidth) {
    auto* lbl = new QLabel(text);
    lbl->setStyleSheet("font-size: 12px; font-weight: 600; color: #334155;");
    if (minWidth > 0) {
        lbl->setMinimumWidth(minWidth);
    }
    return lbl;
}

QPushButton* GarminUiHelper::makePrimaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setProperty("btnRole", "primary");
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    return btn;
}

QPushButton* GarminUiHelper::makeSecondaryButton(const QString& text) {
    auto* btn = new QPushButton(text);
    btn->setProperty("btnRole", "secondary");
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(34);
    return btn;
}

QLabel* GarminUiHelper::makeBadge(const QString& text, BadgeTone tone) {
    auto* badge = new QLabel(text);
    setBadgeTone(badge, tone);
    return badge;
}

void GarminUiHelper::setBadgeTone(QLabel* badge, BadgeTone tone) {
    QString bg = "#f8fafc";
    QString fg = "#334155";
    QString border = "#cbd5e1";

    switch (tone) {
    case BadgeTone::Info:
        bg = "#e0f2fe";
        fg = "#0369a1";
        border = "#bae6fd";
        break;
    case BadgeTone::Success:
        bg = "#ecfdf5";
        fg = "#047857";
        border = "#a7f3d0";
        break;
    case BadgeTone::Warning:
        bg = "#fffbeb";
        fg = "#b45309";
        border = "#fde68a";
        break;
    case BadgeTone::Neutral:
    default:
        break;
    }

    badge->setStyleSheet(
        QString("QLabel { background-color: %1; color: %2; border: 1px solid %3; "
                "font-weight: 600; font-size: 12px; padding: 5px 12px; border-radius: 999px; }")
            .arg(bg, fg, border));
}

QLineEdit* GarminUiHelper::makeLineEdit(const QString& placeholder, int minWidth) {
    auto* le = new QLineEdit;
    le->setPlaceholderText(placeholder);
    le->setMinimumHeight(36);
    le->setMinimumWidth(minWidth);
    return le;
}

QComboBox* GarminUiHelper::makeComboBox(const QStringList& items, int minWidth) {
    auto* cb = new QComboBox;
    cb->setView(new QListView(cb));
    cb->addItems(items);
    cb->setMinimumHeight(36);
    cb->setMinimumWidth(minWidth);
    cb->setCursor(Qt::PointingHandCursor);
    return cb;
}

QListWidget* GarminUiHelper::makeListWidget(int minHeight) {
    auto* lw = new QListWidget;
    lw->setMinimumHeight(minHeight);
    return lw;
}

QSpinBox* GarminUiHelper::makeSpinBox(int minVal, int maxVal, int value,
                                      const QString& suffix, int minWidth) {
    auto* sb = new QSpinBox;
    sb->setRange(minVal, maxVal);
    sb->setValue(value);
    if (!suffix.isEmpty()) {
        sb->setSuffix(suffix);
    }
    styleSpinBox(sb, minWidth);
    return sb;
}

QDoubleSpinBox* GarminUiHelper::makeDoubleSpinBox(double minVal, double maxVal, double value,
                                                  int decimals, double step,
                                                  const QString& suffix, int minWidth) {
    auto* dsb = new QDoubleSpinBox;
    dsb->setRange(minVal, maxVal);
    dsb->setDecimals(decimals);
    dsb->setSingleStep(step);
    dsb->setValue(value);
    if (!suffix.isEmpty()) {
        dsb->setSuffix(suffix);
    }
    styleSpinBox(dsb, minWidth);
    return dsb;
}

void GarminUiHelper::styleSpinBox(QAbstractSpinBox* spinBox, int minWidth) {
    spinBox->setMinimumHeight(36);
    spinBox->setMinimumWidth(minWidth);
    spinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
}

void GarminUiHelper::setStatus(QLabel* label, const QString& text, bool isError) {
    label->setText(text);
    label->setStyleSheet(
        isError
            ? "font-size: 12px; font-weight: 600; color: #b91c1c;"
            : "font-size: 12px; color: #64748b;");
}

} // namespace endurancehub