#ifndef CAPTURE_H
#define CAPTURE_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPointer>
#include <QScreen>
#include <QPixmap>
#include <QWidget>
#include <QScreen>
#include <QList>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QRect>
#include <QPointer>
#include <QPushButton>
#include <QString>
#include <QDebug>
#include "item/zgraphicsview.h"
#include "./tool_bar/toolbar.h"
#include "./helper/capturehelper.h"
#include "communication.h"
#include "windowsrect.h" // 引用位置在 Qt 库之后，避免 x11 库冲突

namespace Ui {
class CaptureLogDlg;
}

class Capture : public QWidget
{
    Q_OBJECT
public:
    explicit Capture(QWidget *parent = nullptr);
    ~Capture();

    void startEnumWindowsRect();  // 自动捕捉遍历所有窗口

private:
    void initUI();
    void initConnect();
    void setOriginalPixmap();
    void setGrayCoverPixmap(const QRectF rt = QRectF());
    QScreen* currentScreen(const QPoint &pos = QCursor::pos()) const;



    void printfDebug(QMouseEvent *e, QPointF scenePos);

    void setItemProperty(QGraphicsItem* item, QString desciption);   //设置图形项的属性

    void showCustomWidget(QWidget* w);

    QPoint customWidgetShowPositionRule(const CustomWidgetType& cwt);

    void setMovePickedRect();
    void setCursorShape(const OrientationType &type, const QPoint &pt);
    void preDestruction();             // 销毁对象之前的清理工作

private slots:
    void onMousePress(QMouseEvent *e);      // 实际的此函数的重载鼠标相关
    void onMouseRelease(QMouseEvent *e);      //鼠标移动
    void onMouseMove(QMouseEvent *e);      //鼠标移动

public slots:
    void onTopBar(const TopBarData& date);
    void onBottomBar(const BottomBarData& date);

private:
    void dealMousePressEvent(QMouseEvent *e);
    void dealMouseReleaseEvent(QMouseEvent *e);
    void dealMouseMoveEvent(QMouseEvent *e);
    void updateView(QMouseEvent *e);          // 更新其所在的显示区域。类似于 paintEvent 实时刷新

    // QWidget interface
protected:
    void closeEvent(QCloseEvent *e) override;

private:
    Ui::CaptureLogDlg*         ui_logDlg;
    ZGraphicsView*             m_view;
    QGraphicsScene*            m_scene;
    QGraphicsPixmapItem*       m_bakgPixItem;
    QGraphicsPathItem*         m_grayCoverItem;
    QPointer<ToolBar>          m_bar;

    QList<QScreen *>           m_screens;
    QScreen*                   m_mainScrn;
    QPixmap                    m_origPix;            // 原始象图, 初次赋值后，设计为只读模式
    QRect                      m_vdRect;             // virtual Desktop Rect;


    bool                       m_bFistUse;       // true-已经按下; false-还没有按过 是否按下过第一次
    bool                       m_bAutoDetectRect;    // 是否自动监测矩形
    OrientationType            m_stretchPickedRectOrieType;
    ActionType                 m_actType;            // 当前的操作状态
    Node                       m_node;               // 一次操作的集合
    PaintNode                  m_paintNode;          // 当前绘画元素
    std::vector<PaintNode>     m_undo;               // 撤销-图案元素
    std::vector<PaintNode>     m_redo;               // 重做-图案元素


};

const QRect xrectToQRect(const XRECT &rect);

#endif // CAPTURE_H
