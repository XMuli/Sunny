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
    void updateNode(const Node& node);

    QRectF boundingRect() const override;
    void paint(QPainter* pa, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

    Node node() const;
    void setNode(const Node &newNode);
    ShapeType shapeType() const;
    void setShapeType(ShapeType newShapeType);

private:
    void drawArrow(QPainter* pa);
    void drawLine(QPainter* pa);
    void drawPolyline(QPainter* pa);
    void drawSmoothCurve(QPainter* pa);

private:
    ShapeType m_shapeType;
    Node m_node;

};

#endif // CUSTOMGRAPHICSSHAPEITEM_H
