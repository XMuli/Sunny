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
#include "verlinewithspace.h"
#include "../helper/paintbarhelper.h"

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
    QList<QToolButton*> childrenTopBtn();
    QList<QWidget*> childrenBottomDlg();
    QList<VerLineWithSpace*> childrenBottomDlgLine();

    bool dectTopBtnHasChecked();                   // 检测上面按钮是否有被按下
    void switchBottomDlg(const PaintType type, const bool colorPickVisible = true);

public slots:
    void onTopBtn();
    void onButtonBtn();

private:
    Ui::ToolBar    *ui;
    Ui::TopBar     *ui_top_bar;
    Ui::BottomBar  *ui_bottom_bar;
};


#endif // TOOLBAR_H
