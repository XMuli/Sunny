#ifndef CUSTOMGRAPHICSSHAPEITEM_H
#define CUSTOMGRAPHICSSHAPEITEM_H

#include <QAbstractGraphicsShapeItem>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include "../helper/capturehelper.h"

enum class ShapeType {
    Arrow,
    Line,
    Polyline,
    manualCurve
};

class CustomGraphicsShapeItem : public QAbstractGraphicsShapeItem
{
public:
    CustomGraphicsShapeItem(ShapeType type, QGraphicsItem* parent = nullptr);

    void setRect(const QRectF &rect);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

    Node node() const;
    void setNode(const Node &newNode);
    ShapeType shapeType() const;
    void setShapeType(ShapeType newShapeType);

private:
    void drawArrow(QPainter* painter);
    void drawLine(QPainter* painter);
    void drawPolyline(QPainter* painter);
    void drawSmoothCurve(QPainter* painter);



private:
    ShapeType m_shapeType;
    Node m_node;

};

#endif // CUSTOMGRAPHICSSHAPEITEM_H
