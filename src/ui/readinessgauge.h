#ifndef ENDURANCEHUB_READINESSGAUGE_H
#define ENDURANCEHUB_READINESSGAUGE_H

#include <QString>
#include <QWidget>

namespace endurancehub {

// Vereiste 51: useful Qt class (self made)
// ReadinessGauge is een eigen QWidget die met QPainter een cirkelboog, score en statuslabel
// tekent in Garmin Connect-stijl. Zo scheiden we de visuele gauge van de formulierlogica.
class ReadinessGauge : public QWidget {
    Q_OBJECT
public:
    explicit ReadinessGauge(QWidget* parent = nullptr);

    int score() const { return score_; }
    QSize minimumSizeHint() const override { return QSize(180, 180); }
    QSize sizeHint() const override { return QSize(210, 210); }

public slots:
    void setScore(int score);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int score_ = 70;
    QString statusText_ = "READY";
};

} // namespace endurancehub

#endif // ENDURANCEHUB_READINESSGAUGE_H