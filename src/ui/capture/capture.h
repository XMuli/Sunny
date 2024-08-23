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
#include "windowsrect.h" // 引用位置在 Qt 库之后，避免 x11 库冲突

namespace Ui {
class CaptureLogDlg;
}

class Capture : public QWidget
{
    Q_OBJECT
public:
    explicit Capture(QWidget *parent = nullptr);
    virtual ~Capture();

private:
    void initUI();
    void originalPixmap();
    QScreen* currentScreen(const QPoint &pos = QCursor::pos()) const;


    void setItemProperty(QGraphicsItem* item, QString desciption);   //设置图形项的属性

private slots:
    void onMousePress(QMouseEvent *e);      // 实际的此函数的重载鼠标相关
    void onMouseRelease(QMouseEvent *e);      //鼠标移动
    void onMouseMove(QMouseEvent *e);      //鼠标移动

private:
    // void dealMousePressEvent(QMouseEvent *e);
    // void dealMouseReleaseEvent(QMouseEvent *e);
    // void dealMouseMoveEvent(QMouseEvent *e);

private:
    Ui::CaptureLogDlg*         ui_logDlg;
    ZGraphicsView*             m_view;
    QGraphicsScene*            m_scene;
    QGraphicsPixmapItem*       m_bakgPixItem;
    QPointer<ToolBar>          m_bar;

    bool                       m_bFistUse;       // true-已经按下; false-还没有按过 是否按下过第一次
    bool                       m_bAutoDetectRect;    // 是否自动监测矩形
    ActionType                 m_actType;         // 当前的操作状态

    QList<QScreen *>           m_screens;
    QScreen*                   m_mainScrn;
    QPixmap                    m_origPix;            // 原始象图, 初次赋值后，设计为只读模式
    QRect                      m_vdRect;             // virtual Desktop Rect;
    // test
    // QPushButton*               m_btn;  // test temp

};

#endif // CAPTURE_H
