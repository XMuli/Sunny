#ifndef TOOLBAR_H
#define TOOLBAR_H

#include <QWidget>
#include <QObject>
#include <QList>
#include <QDomElement>
#include <QString>
#include <QToolButton>
#include <QGridLayout>
#include <QPointer>
#include <QScreen>
#include <QGuiApplication>

namespace Ui {
class ToolBar;
class TopBar;
class BottomBar;
}


class ToolBar : public QWidget
{
    Q_OBJECT

public:
    explicit ToolBar(QWidget *parent = nullptr);
    ~ToolBar();

private:
    void initUI();

private:
    Ui::ToolBar    *ui;
    Ui::TopBar     *ui_top_bar;
    Ui::BottomBar  *ui_bottom_bar;
};

double dpiScale(const QScreen* scrn = qGuiApp->primaryScreen());


#endif // TOOLBAR_H
