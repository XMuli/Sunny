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
#include <QDebug>
#include <QEvent>
#include "colorpicker.h"
#include "groupdlg.h"
#include "verlinewithspace.h"
#include "../helper/paintbarhelper.h"
#include "../item/graphicstextitem.h"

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

    void printfInfo() const {
        qDebug() << "-------------------TopBarData-------------------";
        qDebug() << "PaintType:" << static_cast<int>(type) << "tb:" << tb;
    }
};

struct BottomBarData
{
    PaintType    type;
    int          id = -1;
    bool         checked = false;
    GroupDlg*    dlg = nullptr;
    ColorPicker* colorDlg = nullptr;  // nullptr-则是点击GroupDlg; 非nullptr-点击ColorPicker

    BottomBarData(PaintType type, int id, bool checked, GroupDlg* dlg = nullptr, ColorPicker* colorDlg = nullptr)
        : type(type), id(id), checked(checked), dlg(dlg), colorDlg(colorDlg) {}

    void printfInfo() const {
        qDebug() << "-------------------BottomBarData-------------------";
        qDebug() << "PaintType:" << static_cast<int>(type) << "id:" << id << "checked:" << checked << "dlg:" << dlg << "colorDlg:" << colorDlg;
    }
};

struct BottomBarOtherData
{
    PaintType type;           // 马赛克，字体，序号这种有额外控件的 进行消息传递
    int id = -1;
    int fuzzyBlur  = 6;
    int fuzzyMosaic = 6;      // PST_fuzzy
    TextStyles textStyles = TextStyle::TextStyleNone;
    int fontPt = 10;    //磅      磅（Points, pt）、毫米（mm）、像素（px）之间的关系：
    QFont font = QFont("Segoe UI", 10);

    // 带参数的构造函数
    BottomBarOtherData() {}
    BottomBarOtherData(PaintType t, int i, int fb, int fm)
        : type(t), id(i), fuzzyBlur(fb), fuzzyMosaic(fm) {}
};

class ToolBar : public QWidget
{
    Q_OBJECT

public:
    explicit ToolBar(QWidget *parent = nullptr);
    ~ToolBar();
    bool dectTopBtnHasChecked();                   // 检测上面按钮是否有被按下
    void transposePaintBar(const bool& bTranspose = false);  // true-PaintToolBar在上，PaintCtrlBar在下; false- 颠倒一下顺序
    BottomBarOtherData da() const;

    void setDa(const BottomBarOtherData &newDa);
    void setPenWidthPoint(int id = -1);            // 仅供外部，滑轮滚动，其点所在位置也更随改变

private:
    void initUI();
    QList<QToolButton*> childrenTopBtn();
    QList<QWidget*> childrenBottomDlg();
    QList<VerLineWithSpace*> childrenBottomDlgLine();
    int deteBottomBtnChecked(const PaintType& type);

    void switchBottomDlg(const PaintType type, const bool colorPickVisible = true);
    void setFuzzlySliderVisible(PaintType type, int id);

signals:
    void sigTopBar(const TopBarData& date);
    void sigBottomBar(BottomBarData date);
    void sigBottomBarOther(const BottomBarOtherData& da);

public slots:
    void onTopBtn();
    void onBottomBtn(int id, bool checked);
    void onAutoDisableUndoAndRedo(const bool& undoDisable, const bool& redoDisable);
    void onBottomBarUIChanged(const BottomBarOtherData& date);     // 马赛克状态响应滑轮，其滑动条的滚动
    void onFontPtChanged(int pt);                                  // 影响鼠标滑轮滚动，文本编辑框的字号磅数发生改变

private slots:
    void onSliderFuzzy(int value);
    void onFontFamily(const QFont &f);
    void onFontSize(const QString &val);
    void onPickedColor(const QColor& color);

protected:
    void enterEvent(QEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    Ui::ToolBar    *ui;
    Ui::TopBar     *ui_top_bar;
    Ui::BottomBar  *ui_bottom_bar;
    BottomBarOtherData m_da;
};


#endif // TOOLBAR_H
