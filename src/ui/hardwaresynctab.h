#pragma once
#include <QWidget>

namespace endurancehub {

class HardwareSyncTab : public QWidget
{
    Q_OBJECT

public:
    explicit HardwareSyncTab(QWidget* parent = nullptr);
};

}