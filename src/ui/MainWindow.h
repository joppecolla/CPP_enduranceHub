#ifndef ENDURANCEHUB_MAINWINDOW_H
#define ENDURANCEHUB_MAINWINDOW_H

#include <QMainWindow>
#include <vector>

class QLabel;
class QPushButton;
class QStackedWidget;

namespace endurancehub {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void selectTab(int index);

private:
    void applyGlobalStylesheet();
    void updateNavStyles();

    QStackedWidget* stack_;
    QLabel* pageTitleLabel_;
    std::vector<QPushButton*> navButtons_;
    std::vector<QString> pageTitles_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_MAINWINDOW_H