#include "ui/garminUiHelper.h"

#include <QAbstractSpinBox>
#include <QCalendarWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QCoreApplication>
#include <QEvent>
#include <QStyle>
#include <QTextCharFormat>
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
        QLabel#brandTitle {
            color: #ffffff;
            font-size: 22px;
            font-weight: 800;
            letter-spacing: -0.5px;
        }
        QLabel#brandSub {
            color: #94a3b8;
            font-size: 11px;
        }
        QLabel#sidebarFooter {
            color: #64748b;
            font-size: 11px;
            padding: 0 18px;
        }
        QLabel#topBarTitle {
            font-size: 16px;
            font-weight: 700;
            color: #0f172a;
        }
        QPushButton#navButton {
            background-color: transparent;
            color: #cbd5e1;
            border: none;
            border-left: 3px solid transparent;
            text-align: left;
            padding: 10px 18px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton#navButton:hover {
            background-color: #1c1c1c;
            color: #ffffff;
        }
        QPushButton#navButton:checked {
            background-color: #1e293b;
            color: #ffffff;
            border-left: 3px solid #007cc3;
            font-weight: 700;
        }
        QLabel#demoBanner {
            background-color: #fef3c7;
            color: #92400e;
            font-size: 12px;
            font-weight: 600;
            padding: 6px 12px;
            border-bottom: 1px solid #fcd34d;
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
        QFrame[metricCard="true"] {
            background-color: #ffffff;
            border: 1px solid #e1e4e8;
            border-radius: 12px;
        }
        QFrame[metricCard="true"] QSpinBox {
            border: 1px solid #d0d7de;
            border-radius: 6px;
            padding: 4px 8px;
            font-size: 14px;
            font-weight: 600;
            background: #f6f8fa;
            color: #1f2328;
        }
        QLabel[cardHeader="true"] {
            font-size: 14px;
            font-weight: 600;
            color: #1f2328;
        }
        QLabel[cardBigValue="true"] {
            font-size: 36px;
            font-weight: 400;
            color: #1f2328;
        }
        QLabel[cardValue="true"] {
            font-size: 14px;
            font-weight: 500;
            color: #1f2328;
        }
        QLabel[cardValue="true"][tone="good"] { font-weight: 600; color: #1a7f37; }
        QLabel[cardValue="true"][tone="info"] { font-weight: 600; color: #0b6efd; }
        QLabel[cardValue="true"][tone="bad"] { font-weight: 600; color: #cf222e; }
        QLabel[cardCaption="true"] {
            font-size: 11px;
            color: #656d76;
        }
        QFrame[energyBar="track"] {
            background-color: #eef2f6;
            border-radius: 7px;
        }
        QFrame[energyBar="fill"] {
            background-color: #0b6efd;
            border-radius: 7px;
        }
        QFrame[energyBar="fill"][tone="good"] { background-color: #1a7f37; }
        QFrame[energyBar="fill"][tone="bad"] { background-color: #cf222e; }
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
        QFrame[goalBox="true"] {
            background-color: transparent;
            border: none;
            border-radius: 8px;
        }
        QFrame[goalBox="true"][tone="active"] {
            border: 1.5px solid #007cc3;
        }
        QPushButton[btnRole="secondary"][presetBtn="true"] {
            padding: 6px 12px;
        }
        QPushButton[btnRole="secondary"][presetBtn="true"][tone="active"] {
            background-color: #f0f9ff;
            color: #007cc3;
            border: 1.5px solid #007cc3;
            font-weight: 700;
        }
        QDialog[sleepDialog="true"] {
            background-color: #ffffff;
            border-radius: 12px;
        }
        QDialog[sleepDialog="true"] QLabel {
            color: #1f2328;
            font-family: 'Segoe UI';
        }
        QDialog[sleepDialog="true"] QLabel[dialogTitle="true"] {
            font-size: 17px;
            font-weight: bold;
        }
        QDialog[sleepDialog="true"] QLabel[dialogSub="true"] {
            color: #656d76;
            font-size: 12px;
        }
        QDialog[sleepDialog="true"] QSpinBox, QDialog[sleepDialog="true"] QLineEdit {
            padding: 8px;
            border: 1px solid #d0d7de;
            border-radius: 8px;
            font-size: 14px;
            background: #f6f8fa;
        }
        QDialog[sleepDialog="true"] QPushButton {
            background-color: #0b6efd;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px;
            font-weight: bold;
            font-size: 14px;
        }
        QDialog[sleepDialog="true"] QPushButton:hover {
            background-color: #0958cc;
        }
        QLabel[sectionLabel="true"] {
            font-size: 12px;
            font-weight: 600;
            color: #334155;
        }
        QLabel[badge="true"] {
            background-color: #f8fafc;
            color: #334155;
            border: 1px solid #cbd5e1;
            font-weight: 600;
            font-size: 12px;
            padding: 5px 12px;
            border-radius: 999px;
        }
        QLabel[badge="true"][tone="info"] {
            background-color: #e0f2fe;
            color: #0369a1;
            border-color: #bae6fd;
        }
        QLabel[badge="true"][tone="success"] {
            background-color: #ecfdf5;
            color: #047857;
            border-color: #a7f3d0;
        }
        QLabel[badge="true"][tone="warning"] {
            background-color: #fffbeb;
            color: #b45309;
            border-color: #fde68a;
        }
        QLabel[statusText="true"] {
            font-size: 12px;
            color: #64748b;
        }
        QLabel[statusText="true"][tone="error"] {
            font-weight: 600;
            color: #b91c1c;
        }
        QLabel[emphasisValue="true"] {
            font-size: 14px;
            font-weight: 600;
            color: #0f172a;
        }
        QLabel[itemTitle="true"] {
            font-size: 15px;
            font-weight: 700;
            color: #0f172a;
        }
        QPushButton[btnRole="primary"][softDisabled="true"]:disabled {
            background-color: #93c5fd;
            border-color: #93c5fd;
            color: #ffffff;
        }
        QProgressBar[slimBar="true"] {
            background-color: #e2e8f0;
            border: none;
            border-radius: 6px;
            text-align: center;
            font-size: 11px;
            font-weight: 600;
            color: #0f172a;
        }
        QProgressBar[slimBar="true"]::chunk {
            background-color: #007cc3;
            border-radius: 6px;
        }
        QProgressBar[slimBar="true"][tone="warn"]::chunk {
            background-color: #d97706;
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

        /* ---------- Algemene tekststijlen ---------- */
        QLabel[pageTitle="true"] {
            font-size: 30px;
            font-weight: 300;
            color: #0f172a;
        }
        QLabel[sectionTitle="true"] {
            font-size: 15px;
            font-weight: 700;
            color: #0f172a;
            padding-top: 4px;
        }
        QLabel[fieldLabel="true"] {
            font-size: 12px;
            font-weight: 600;
            color: #334155;
        }
        QLabel[statusInfo="true"] {
            background-color: #ecfdf5;
            color: #047857;
            border: 1px solid #a7f3d0;
            border-radius: 6px;
            padding: 8px 12px;
            font-size: 12px;
            font-weight: 600;
        }
        QLabel[statusError="true"] {
            background-color: #fef2f2;
            color: #b91c1c;
            border: 1px solid #fecaca;
            border-radius: 6px;
            padding: 8px 12px;
            font-size: 12px;
            font-weight: 600;
        }
        QFrame[divider="true"] {
            background-color: #e2e8f0;
            border: none;
        }
        QPushButton[btnRole="link"] {
            background: transparent;
            border: none;
            color: #007cc3;
            font-size: 14px;
            font-weight: 600;
            padding: 4px 0px;
            text-align: left;
        }
        QPushButton[btnRole="link"]:hover {
            color: #0066a1;
            text-decoration: underline;
        }
        QToolButton[menuButton="true"] {
            background: transparent;
            border: none;
            border-radius: 4px;
            color: #334155;
            font-size: 18px;
            font-weight: 700;
            padding: 0px 8px;
        }
        QToolButton[menuButton="true"]:hover {
            background-color: #e2e8f0;
        }
        QToolButton[menuButton="true"]::menu-indicator {
            image: none;
        }
        QMenu {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 18px;
            border-radius: 4px;
            font-size: 13px;
        }
        QMenu::item:selected {
            background-color: #e0f2fe;
            color: #0f172a;
        }
        QPlainTextEdit {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 8px;
            font-size: 13px;
        }
        QPlainTextEdit:focus {
            border-color: #007cc3;
        }
        QDateEdit {
            padding: 6px 12px;
            min-width: 130px;
        }
        QDateEdit::drop-down {
            border: none;
            width: 28px;
        }
        QDateEdit::down-arrow {
            width: 0px;
            height: 0px;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 6px solid #475569;
            margin-right: 10px;
        }

        /* ---------- Kalender-pop-up ---------- */
        QCalendarWidget {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
        }
        QCalendarWidget QWidget#qt_calendar_navigationbar {
            background-color: #ffffff;
            border-bottom: 1px solid #e2e8f0;
            padding: 4px;
        }
        QCalendarWidget QToolButton {
            color: #0f172a;
            background: transparent;
            border: none;
            border-radius: 4px;
            font-size: 14px;
            font-weight: 600;
            padding: 4px 8px;
        }
        QCalendarWidget QToolButton:hover {
            background-color: #e0f2fe;
        }
        QCalendarWidget QToolButton::menu-indicator {
            image: none;
            width: 0px;
        }
        QCalendarWidget QSpinBox {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 4px;
            selection-background-color: #007cc3;
        }
        QCalendarWidget QAbstractItemView {
            background-color: #ffffff;
            color: #0f172a;
            font-size: 13px;
            outline: none;
            selection-background-color: #007cc3;
            selection-color: #ffffff;
        }
        QCalendarWidget QAbstractItemView:disabled {
            color: #cbd5e1;
        }

        /* ---------- Workout-bouwer ---------- */
        QLineEdit[titleEdit="true"] {
            font-size: 26px;
            font-weight: 300;
            background: transparent;
            border: 1px solid transparent;
            padding: 4px 8px;
        }
        QLineEdit[titleEdit="true"]:hover, QLineEdit[titleEdit="true"]:focus {
            background-color: #ffffff;
            border-color: #cbd5e1;
        }
        QLineEdit[titleEdit="true"][invalid="true"] {
            background-color: #fef2f2;
            border-color: #dc2626;
        }
        QTableWidget#workoutTable {
            border: none;
            border-top: 1px solid #e2e8f0;
            border-radius: 0px;
            font-size: 14px;
        }
        QTableWidget#workoutTable::item {
            border-bottom: 1px solid #e2e8f0;
            padding-left: 8px;
        }
        QTableWidget#workoutTable::item:selected {
            background-color: #f1f5f9;
            color: #0f172a;
        }
        QFrame[stepCard="true"] {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
        }
        QFrame[stepCard="true"]:hover {
            border-color: #94a3b8;
        }
        QFrame[stepEditor="true"] {
            background-color: #ffffff;
            border: 2px solid #007cc3;
            border-radius: 6px;
        }
        QFrame[stepHeader="true"] {
            background-color: #f8fafc;
            border: none;
            border-top-right-radius: 6px;
        }
        QFrame[stepStripe="warmup"] { background-color: #dc2626; border: none; border-top-left-radius: 6px; border-bottom-left-radius: 6px; }
        QFrame[stepStripe="run"] { background-color: #1976d2; border: none; border-top-left-radius: 6px; border-bottom-left-radius: 6px; }
        QFrame[stepStripe="recovery"] { background-color: #94a3b8; border: none; border-top-left-radius: 6px; border-bottom-left-radius: 6px; }
        QFrame[stepStripe="rest"] { background-color: #64748b; border: none; border-top-left-radius: 6px; border-bottom-left-radius: 6px; }
        QFrame[stepStripe="cooldown"] { background-color: #16a34a; border: none; border-top-left-radius: 6px; border-bottom-left-radius: 6px; }
        QLabel[stepTitle="true"] {
            font-size: 14px;
            font-weight: 600;
            color: #0f172a;
        }
        QLabel[stepValue="true"] {
            font-size: 15px;
            color: #0f172a;
        }
        QLabel[stepCaption="true"] {
            font-size: 12px;
            color: #007cc3;
        }
        QFrame[repeatBlock="true"] {
            background-color: #eef2f7;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
        }
        QListWidget#reorderList {
            background-color: transparent;
            border: none;
        }
        QListWidget#reorderList::item {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
            padding: 10px 12px;
            font-size: 14px;
        }
        QListWidget#reorderList::item:selected {
            background-color: #e0f2fe;
            border-color: #007cc3;
        }
    )";
}

QFrame* GarminUiHelper::makeCard(const QString& titleText, QLayout* contentLayout) {
    auto* card = new QFrame;
    card->setProperty("garminCard", true);

    auto* outer = new QVBoxLayout(card);
    outer->setContentsMargins(20, 18, 20, 18);
    outer->setSpacing(14);

    auto* title = new QLabel(titleText.toUpper());
    title->setProperty("cardTitle", true);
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
    lbl->setProperty("sectionLabel", true);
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
    // De kleuren van elke tone staan in appStyleSheet() (QLabel[badge="true"][tone="..."])
    QString name;
    switch (tone) {
    case BadgeTone::Info:
        name = "info";
        break;
    case BadgeTone::Success:
        name = "success";
        break;
    case BadgeTone::Warning:
        name = "warning";
        break;
    case BadgeTone::Neutral:
    default:
        break;
    }
    badge->setProperty("badge", true);
    setTone(badge, name);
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

QDateEdit* GarminUiHelper::makeDateEdit(const QDate& date) {
    auto* edit = new QDateEdit(date);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat("dd/MM/yyyy");
    edit->setMinimumHeight(36);
    edit->setCursor(Qt::PointingHandCursor);

    QCalendarWidget* calendar = edit->calendarWidget();
    calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    calendar->setFirstDayOfWeek(Qt::Monday);
    // Weekend niet in fel rood: de kleur van dagen zit niet in de stylesheet maar in QTextCharFormat.
    QTextCharFormat weekend;
    weekend.setForeground(QColor("#475569"));
    calendar->setWeekdayTextFormat(Qt::Saturday, weekend);
    calendar->setWeekdayTextFormat(Qt::Sunday, weekend);
    QTextCharFormat header;
    header.setForeground(QColor("#64748b"));
    header.setFontWeight(QFont::DemiBold);
    calendar->setHeaderTextFormat(header);
    return edit;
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

void GarminUiHelper::setTone(QWidget* widget, const QString& tone) {
    widget->setProperty("tone", tone);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    // Net als setStyleSheet() een StyleChange sturen: zo herberekenen kaders en knoppen hun afmetingen
    // (een andere rand of een vetter lettertype), anders volgt de layout de nieuwe stijl pas later.
    QEvent styleChange(QEvent::StyleChange);
    QCoreApplication::sendEvent(widget, &styleChange);
    widget->updateGeometry();
}

void GarminUiHelper::setStatus(QLabel* label, const QString& text, bool isError) {
    label->setText(text);
    label->setProperty("statusText", true);
    setTone(label, isError ? "error" : "");
}

} // namespace endurancehub