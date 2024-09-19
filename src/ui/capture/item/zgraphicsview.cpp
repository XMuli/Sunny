#include "zgraphicsview.h"
#include <QPoint>

ZGraphicsView::ZGraphicsView(QWidget *parent)
{
    setFrameShape(QFrame::NoFrame); // fix: 按下方向键盘和鼠标滚动滑动，照成 1px 抖动
    // setFocusPolicy(Qt::StrongFocus);  // 设置强焦点策略，确保捕获所有按键事件，包括 Tab 键
}

void ZGraphicsView::mousePressEvent(QMouseEvent *e)
{
    emit sigMousePress(e);
    QGraphicsView::mousePressEvent(e);
}

void ZGraphicsView::mouseReleaseEvent(QMouseEvent *e)
{
    // QPoint point=e->pos();             //QGraphicsView的坐标
    emit sigMouseRelease(e);
    QGraphicsView::mouseReleaseEvent(e);
}

void ZGraphicsView::mouseMoveEvent(QMouseEvent *e)
{
    emit sigMouseMove(e);
    QGraphicsView::mouseMoveEvent(e);
}

void ZGraphicsView::mouseDoubleClickEvent(QMouseEvent *e)
{
    emit sigMouseDoubleClickEvent(e);
}

// void ZGraphicsView::keyPressEvent(QKeyEvent *e)
// {
//     QGraphicsView::keyPressEvent(e);// do nothing; fix: 同时实现 keyPressEvent 和 keyReleaseEvent，且不传递到基类; 修键盘事件背景标移动抖动
// }

void ZGraphicsView::keyReleaseEvent(QKeyEvent *e)
{
    emit sigKeyRelease(e);
    QGraphicsView::keyReleaseEvent(e);  // fix: 注释掉可防止 方向按键的移动，背景图会轻微上下偏移 1px，不被固定
}

void ZGraphicsView::wheelEvent(QWheelEvent *e)
{
    emit sigWheel(e);
    QGraphicsView::wheelEvent(e);  //fix: 注释掉可防止 滑轮滚动，背景图会轻微上下偏移 1px，不被固定
}

void ZGraphicsView::closeEvent(QCloseEvent *e)
{
    emit sigClose(e);
    QGraphicsView::closeEvent(e);
}


