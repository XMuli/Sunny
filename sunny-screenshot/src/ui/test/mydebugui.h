#ifndef MYDEBUGUI_H
#define MYDEBUGUI_H

#include <QWidget>

namespace Ui {
class MyDebugUI;
}

class MyDebugUI : public QWidget
{
    Q_OBJECT

public:
    explicit MyDebugUI(QWidget *parent = nullptr);
    ~MyDebugUI();

private:
    Ui::MyDebugUI *ui;
};

#endif // MYDEBUGUI_H
