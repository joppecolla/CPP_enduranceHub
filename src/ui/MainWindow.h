#ifndef ENDURANCEHUB_MAINWINDOW_H
#define ENDURANCEHUB_MAINWINDOW_H

#include <QMainWindow>

namespace endurancehub {

// Hosts the tabs; contains no training logic itself
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_MAINWINDOW_H
