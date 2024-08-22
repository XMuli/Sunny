#include "zgraphicsview.h"
#include <QMouseEvent>
#include <QPoint>

ZGraphicsView::ZGraphicsView(QWidget *parent)
{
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
