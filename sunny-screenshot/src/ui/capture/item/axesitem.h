#ifndef AXESITEM_H
#define AXESITEM_H

#include <QPen>
#include <QRectF>
#include <QPainter>
#include <QAbstractGraphicsShapeItem>
#include <QStyleOptionGraphicsItem>

class AxesItem : public QAbstractGraphicsShapeItem
{
public:
    AxesItem();

    QRectF boundingRect() const override {
        return QRectF(-1000, -1000, 2000, 2000); // Large enough to cover the scene
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
        Q_UNUSED(option);
        Q_UNUSED(widget);

        painter->setPen(QPen(Qt::red, 2));
        painter->drawLine(0, -900, 0, 900); // Y-axis
        painter->drawLine(-1200, 0, 1200, 0); // X-axis
    }
};

#endif // AXESITEM_H
