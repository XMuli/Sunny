#ifndef CUSTOMGRAPHICSSHAPEITEM_H
#define CUSTOMGRAPHICSSHAPEITEM_H

#include <QAbstractGraphicsShapeItem>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QWidget>
#include "../helper/capturehelper.h"

enum class ShapeType {
    empty,
    rectangle,
    ellipse,
    arrow,
    line,
    polyline,
    manualCurve,
    markpen,
    mosaic,
    blur,
    serial,
    picture  // 添加 Picture 类型
};

class Capture;
class CustomGraphicsShapeItem : public QAbstractGraphicsShapeItem
{
public:
    CustomGraphicsShapeItem(ShapeType type, QGraphicsItem* parent = nullptr, Capture* const capture = nullptr);
    void updatePaintNode(const PaintNode& paNode);

    QRectF boundingRect() const override;
    void paint(QPainter* pa, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

    ShapeType shapeType() const;
    void setShapeType(ShapeType newShapeType);

private:
    void drawRectangle(QPainter* pa);
    void drawEllipse(QPainter* pa);
    void drawArrow(QPainter* pa);
    void drawLine(QPainter* pa);
    void drawPolyline(QPainter* pa);
    void drawManualCurve(QPainter* pa);
    void drawMarkPen(QPainter* pa);
    void drawMosaic(QPainter* pa);
    void drawBlur(QPainter* pa);
    void drawSerial(QPainter* pa);
    void drawPicture(QPainter* pa);  // 添加图片或表情包

private:
    ShapeType m_shapeType;
    PaintNode m_paNode;
    Capture*  m_capture;
};

#endif // CUSTOMGRAPHICSSHAPEITEM_H
