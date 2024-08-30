#include "customgraphicsshapeitem.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

CustomGraphicsShapeItem::CustomGraphicsShapeItem(ShapeType type, QGraphicsItem* parent)
    : QAbstractGraphicsShapeItem(parent), m_shapeType(type)
{
}

void CustomGraphicsShapeItem::setRect(const QRectF &rect)
{
    // 将传入的 QRectF 转换为 Node 结构体中的 QRect
    m_node.pickedRect = rect.toRect();
    m_node.absoluteRect = rect.normalized().toRect(); // 将矩形规范化为正值宽高的矩形

    // 更新绘制起点和终点
    m_node.p1 = rect.topLeft().toPoint();
    m_node.p2 = rect.bottomRight().toPoint();

    // 通知系统需要重绘此项
    prepareGeometryChange();
    update();
}

QRectF CustomGraphicsShapeItem::boundingRect() const
{
    qreal extra = (pen().width() + 20) / 2.0;
    return QRectF(m_node.pickedRect)
        .normalized()
        .adjusted(-extra, -extra, extra, extra);
}

void CustomGraphicsShapeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setPen(pen());
    painter->setBrush(brush());

    switch (m_shapeType) {
    case ShapeType::Arrow:
        drawArrow(painter);
        break;
    case ShapeType::Line:
        drawLine(painter);
        break;
    case ShapeType::Polyline:
        drawPolyline(painter);
        break;
    case ShapeType::manualCurve:
        drawSmoothCurve(painter);
        break;
    }
}

void CustomGraphicsShapeItem::drawArrow(QPainter* painter)
{
    QLineF line(m_node.p1, m_node.p2);
    painter->drawLine(line);

    double arrowHeadLength = 15.0;
    double arrowHeadWidth = 8.0;
    double angle = std::atan2(-line.dy(), line.dx());

    QPointF arrowP1 = m_node.p2 + QPointF(std::sin(angle + M_PI / 2) * arrowHeadWidth,
                                          std::cos(angle + M_PI / 2) * arrowHeadWidth);
    QPointF arrowP2 = m_node.p2 + QPointF(std::sin(angle - M_PI / 2) * arrowHeadWidth,
                                          std::cos(angle - M_PI / 2) * arrowHeadWidth);
    QPointF arrowP3 = m_node.p2 + QPointF(std::cos(angle) * arrowHeadLength,
                                          -std::sin(angle) * arrowHeadLength);

    QPolygonF arrowHead;
    arrowHead << arrowP1 << m_node.p2 << arrowP2 << arrowP3;

    painter->setBrush(Qt::SolidPattern);
    painter->drawPolygon(arrowHead);
}

void CustomGraphicsShapeItem::drawLine(QPainter* painter)
{
    painter->drawLine(m_node.p1, m_node.p2);
}

void CustomGraphicsShapeItem::drawPolyline(QPainter* painter)
{
    if (m_node.trackPos.size() < 2)
        return;

    QPainterPath path(m_node.trackPos[0]);
    for (size_t i = 1; i < m_node.trackPos.size(); ++i) {
        path.lineTo(m_node.trackPos[i]);
    }

    painter->drawPath(path);
}

void CustomGraphicsShapeItem::drawSmoothCurve(QPainter* painter)
{
    if (m_node.trackPos.size() < 2)
        return;

    QPainterPath path(m_node.trackPos[0]);
    for (size_t i = 1; i < m_node.trackPos.size(); ++i) {
        path.quadTo(m_node.trackPos[i - 1], m_node.trackPos[i]);
    }

    painter->drawPath(path);
}

ShapeType CustomGraphicsShapeItem::shapeType() const
{
    return m_shapeType;
}

void CustomGraphicsShapeItem::setShapeType(ShapeType newShapeType)
{
    m_shapeType = newShapeType;
}

Node CustomGraphicsShapeItem::node() const
{
    return m_node;
}

void CustomGraphicsShapeItem::setNode(const Node &newNode)
{
    m_node = newNode;
}
