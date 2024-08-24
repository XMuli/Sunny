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
#include "colorpicker.h"
#include "groupdlg.h"
#include "verlinewithspace.h"
#include "../helper/paintbarhelper.h"

namespace Ui {
class ToolBar;
class TopBar;
class BottomBar;
}

struct TopBarData
{
    PaintType    type;
    QToolButton* tb = nullptr;   // 对应的点击按钮

    TopBarData(PaintType type, QToolButton* tb = nullptr) : type(type), tb(tb)  {}
};

struct BottomBarData
{
    PaintType    type;
    GroupDlg*    dlg = nullptr;
    ColorPicker* colorDlg = nullptr;  // nullptr-则是点击GroupDlg; 非nullptr-点击ColorPicker

    BottomBarData(PaintType type, GroupDlg* dlg = nullptr, ColorPicker* colorDlg = nullptr) : type(type), dlg(dlg), colorDlg(colorDlg) {}
};


class ToolBar : public QWidget
{
    Q_OBJECT

public:
    explicit ToolBar(QWidget *parent = nullptr);
    ~ToolBar();

signals:
    void sigTopBar(const TopBarData& date);
    void sigBottomBar(const BottomBarData& date);

private:
    void initUI();
    QList<QToolButton*> childrenTopBtn();
    QList<QWidget*> childrenBottomDlg();
    QList<VerLineWithSpace*> childrenBottomDlgLine();

    bool dectTopBtnHasChecked();                   // 检测上面按钮是否有被按下
    void switchBottomDlg(const PaintType type, const bool colorPickVisible = true);

public slots:
    void onTopBtn();
    void onBottomBtn(int id, bool checked);

private:
    Ui::ToolBar    *ui;
    Ui::TopBar     *ui_top_bar;
    Ui::BottomBar  *ui_bottom_bar;
};


#endif // TOOLBAR_H
