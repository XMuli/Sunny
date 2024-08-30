#ifndef CUSTOMGRAPHICSSHAPEITEM_H
#define CUSTOMGRAPHICSSHAPEITEM_H

#include <QAbstractGraphicsShapeItem>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include "../helper/capturehelper.h"

enum class ShapeType {
    empty,
    Arrow,
    Line,
    Polyline,
    manualCurve,
    mosaic,
    blur,
    picture  // 添加 Picture 类型
};

class Capture;
class CustomGraphicsShapeItem : public QAbstractGraphicsShapeItem
{
public:
    CustomGraphicsShapeItem(ShapeType type, QGraphicsItem* parent = nullptr, Capture* const capture = nullptr);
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
    void drawManualCurve(QPainter* pa);
    void drawMosaic(QPainter* pa);
    void drawBlur(QPainter* pa);
    void drawPicture(QPainter* pa);  // 添加图片或表情包

private:
    ShapeType m_shapeType;
    Node      m_node;
    Capture*  m_capture;
};

#endif // CUSTOMGRAPHICSSHAPEITEM_H
