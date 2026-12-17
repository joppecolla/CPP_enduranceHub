#pragma once

#include <QString>
#include <QStringList>

class QAbstractSpinBox;
class QComboBox;
class QDate;
class QDateEdit;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QLayout;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QWidget;

namespace endurancehub {

class GarminUiHelper {
public:
    enum class BadgeTone {
        Neutral,
        Info,
        Success,
        Warning
    };

    // Centrale stylesheet voor main.cpp: app.setStyleSheet(GarminUiHelper::appStyleSheet());
    static QString appStyleSheet();

    // Kaarten en tab-containers
    static QFrame* makeCard(const QString& titleText, QLayout* contentLayout);
    static QFrame* makeCard(const QString& titleText, QWidget* contentWidget);
    static void setupScrollableTab(QWidget* tabWidget, QLayout* mainContentLayout);

    // Labels, knoppen en badges
    static QLabel* makeSectionLabel(const QString& text, int minWidth = 0);
    static QPushButton* makePrimaryButton(const QString& text);
    static QPushButton* makeSecondaryButton(const QString& text);
    static QLabel* makeBadge(const QString& text, BadgeTone tone = BadgeTone::Neutral);
    static void setBadgeTone(QLabel* badge, BadgeTone tone);

    // Invoervelden en lijsten
    static QLineEdit* makeLineEdit(const QString& placeholder, int minWidth = 140);
    static QComboBox* makeComboBox(const QStringList& items, int minWidth = 145);
    static QListWidget* makeListWidget(int minHeight = 160);
    static QDateEdit* makeDateEdit(const QDate& date);
    static QSpinBox* makeSpinBox(int minVal, int maxVal, int value,
                                 const QString& suffix = {}, int minWidth = 100);
    static QDoubleSpinBox* makeDoubleSpinBox(double minVal, double maxVal, double value,
                                             int decimals = 1, double step = 1.0,
                                             const QString& suffix = {}, int minWidth = 110);
    static void styleSpinBox(QAbstractSpinBox* spinBox, int minWidth = 100);

    // Zet de eigenschap "tone" van een widget (bv. "good", "info", "bad", of "" voor geen) en laat de stylesheet
    // opnieuw toepassen, zodat de selector [tone="..."] in appStyleSheet() de nieuwe kleur geeft.
    static void setTone(QWidget* widget, const QString& tone);

    // Status-helper
    static void setStatus(QLabel* label, const QString& text, bool isError = false);
};

} // namespace endurancehub