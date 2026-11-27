#ifndef ENDURANCEHUB_MAINWINDOW_H
#define ENDURANCEHUB_MAINWINDOW_H

#include <QMainWindow>

class QListWidget;
class QStackedWidget;

namespace endurancehub {

// Hosts navigation sidebar and stacked views; contains no training logic itself
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QListWidget* navList_;
    QStackedWidget* pages_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_MAINWINDOW_H