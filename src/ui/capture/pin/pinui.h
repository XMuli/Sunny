#ifndef PINUI_H
#define PINUI_H

#include <QWidget>

namespace Ui {
class PinUI;
}

class PinUI : public QWidget
{
    Q_OBJECT

public:
    explicit PinUI(QWidget *parent = nullptr);
    ~PinUI();

private:
    void initUI();

private:
    Ui::PinUI *ui;
};

#endif // PINUI_H
