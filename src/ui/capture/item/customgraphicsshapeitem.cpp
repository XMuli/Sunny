#include "customgraphicsshapeitem.h"
#include <QtMath>
#include "../capture.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

CustomGraphicsShapeItem::CustomGraphicsShapeItem(ShapeType type, QGraphicsItem* parent, Capture * const capture)
    : QAbstractGraphicsShapeItem(parent)
    , m_shapeType(type)
    , m_capture(capture)
{
}

void CustomGraphicsShapeItem::setRect(const QRectF &rect)
{
    // 将传入的 QRectF 转换为 Node 结构体中的 QRect
    m_node.pickedRect = rect.toRect();
    m_node.absoluteRect = rect.normalized().toRect(); // 将矩形规范化为正值宽高的矩形
    m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);

    // 更新绘制起点和终点
    m_node.p1 = rect.topLeft().toPoint();
    m_node.p2 = rect.bottomRight().toPoint();

    // 通知系统需要重绘此项
    prepareGeometryChange();
    update();
}

void CustomGraphicsShapeItem::updateNode(const Node &node)
{
    // 更新绘制起点和终点
    // m_node.p1 = node.p1;
    // m_node.p2 = node.p2;

    m_node = node;

    // 将传入的 QRectF 转换为 Node 结构体中的 QRect
    // m_node.pickedRect = node.pickedRect;
    // m_node.absoluteRect = toAbsoluteRect(node.pickedRect);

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

void CustomGraphicsShapeItem::paint(QPainter* pa, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    pa->setPen(pen());
    pa->setBrush(brush());

    switch (m_shapeType) {
    case ShapeType::Arrow:
        drawArrow(pa);
        break;
    case ShapeType::Line:
        drawLine(pa);
        break;
    case ShapeType::Polyline:
        drawPolyline(pa);
        break;
    case ShapeType::manualCurve:
        drawManualCurve(pa);
        break;
    case ShapeType::mosaic:
        drawMosaic(pa);
        break;
    case ShapeType::blur:
        drawBlur(pa);
        break;
    case ShapeType::picture:
        break;
    }
}

void CustomGraphicsShapeItem::drawArrow(QPainter* pa)
{
#if 1
    QLineF line(m_node.p1, m_node.p2);
    if (qFuzzyCompare(line.length(), qreal(0.)))
        return;

    pa->drawLine(line);
    double angle = qAcos(line.dx() / line.length());
    if (line.dy() >= 0) angle = 2.0 * M_PI - angle;

    int arrowSize = 20;
    QPointF destArrowP1 = m_node.p2 + QPointF(qSin(angle - M_PI / 3) * arrowSize, qCos(angle - M_PI / 3) * arrowSize);
    QPointF destArrowP2 = m_node.p2 + QPointF(qSin(angle - M_PI + M_PI / 3) * arrowSize, qCos(angle - M_PI + M_PI / 3) * arrowSize);

    pa->drawLine(QLineF(destArrowP1, m_node.p2));
    pa->drawLine(QLineF(destArrowP2, m_node.p2));
#else
    QLineF line(m_node.p1, m_node.p2);
    pa->drawLine(line);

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

    pa->setBrush(Qt::SolidPattern);
    pa->drawPolygon(arrowHead);
#endif

}

void CustomGraphicsShapeItem::drawLine(QPainter* pa)
{
    pa->drawLine(m_node.p1, m_node.p2);
}

void CustomGraphicsShapeItem::drawPolyline(QPainter* pa)
{
    if (m_node.trackPos.size() < 2)
        return;

    QPainterPath path(m_node.trackPos[0]);
    for (size_t i = 1; i < m_node.trackPos.size(); ++i) {
        path.lineTo(m_node.trackPos[i]);
    }

    pa->drawPath(path);
}

void CustomGraphicsShapeItem::drawManualCurve(QPainter* pa)
{
    pa->setBrush(Qt::NoBrush);
    const auto& trackPos = m_node.trackPos;

    // 绘制平滑的轨迹
    if (trackPos.size() >= 2) {
        QPainterPath path;
        path.moveTo(trackPos[0]);

        for (int i = 1; i < trackPos.size(); ++i) {
            int n = trackPos.size();
            QPointF p0 = i == 1 ? trackPos[0] : trackPos[i - 2];
            QPointF p1 = trackPos[i - 1];
            QPointF p2 = trackPos[i];
            QPointF p3 = (i == n - 1) ? p2 : trackPos[i + 1];

            // 计算三次样条曲线控制点
            QPointF ctrl1 = p1 + (p2 - p0) / 6.0;
            QPointF ctrl2 = p2 - (p3 - p1) / 6.0;

            path.cubicTo(ctrl1, ctrl2, p2);
        }

        pa->drawPath(path);
    }

    //    // 绘制原始点
    // pa->setPen(QPen(Qt::yellow, 5));
    // for (const auto& point : trackPos) pa->drawPoint(point);
}

void CustomGraphicsShapeItem::drawMosaic(QPainter *pa)
{
    if (!m_capture || m_node.absoluteRect.isEmpty()) return;

    QPixmap& pix = m_capture->origPixCopy(m_node.absoluteRect);
    if (pix.isNull()) return;
    pixelatedMosaic(pix);

    pa->drawPixmap(m_node.absoluteRect, pix);
}

void CustomGraphicsShapeItem::drawBlur(QPainter *pa)
{
    if (!m_capture || m_node.absoluteRect.isEmpty()) return;

    QPixmap& pix = m_capture->origPixCopy(m_node.absoluteRect);
    if (pix.isNull()) return;
    smoothMosaic(pix);

    pix.save("D:/123.png");

    pa->drawPixmap(m_node.absoluteRect, pix);
}

void CustomGraphicsShapeItem::drawPicture(QPainter *pa)
{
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
