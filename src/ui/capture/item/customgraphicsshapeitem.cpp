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

void CustomGraphicsShapeItem::updatePaintNode(const PaintNode &paNode)
{
    // 更新绘制起点和终点
    // m_node.p1 = node.p1;
    // m_node.p2 = node.p2;

    m_paNode = paNode;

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
    return QRectF(m_paNode.node.pickedRect)
        .normalized()
        .adjusted(-extra, -extra, extra, extra);
}

void CustomGraphicsShapeItem::paint(QPainter* pa, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    pa->setPen(m_paNode.pen);
    pa->setBrush(m_paNode.brush);

    switch (m_shapeType) {
    case ShapeType::rectangle:
        drawRectangle(pa);
        break;
    case ShapeType::ellipse:
        drawEllipse(pa);
        break;
    case ShapeType::arrow:
        drawArrow(pa);
        break;
    case ShapeType::line:
        drawLine(pa);
        break;
    case ShapeType::polyline:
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
    case ShapeType::serial:
        drawSerial(pa);
        break;
    case ShapeType::picture:
        break;
    }
}

void CustomGraphicsShapeItem::drawRectangle(QPainter *pa)
{
    pa->setBrush(m_paNode.id == 0 ? Qt::NoBrush : m_paNode.brush);
    pa->drawRect(m_paNode.node.absoluteRect);
}

void CustomGraphicsShapeItem::drawEllipse(QPainter *pa)
{
    pa->setBrush(m_paNode.id == 0 ? Qt::NoBrush : m_paNode.brush);
    pa->drawEllipse(m_paNode.node.absoluteRect);
}

void CustomGraphicsShapeItem::drawArrow(QPainter* pa)
{
#if 1
    QLineF line(m_paNode.node.p1, m_paNode.node.p2);
    if (qFuzzyCompare(line.length(), qreal(0.)))
        return;

    pa->drawLine(line);
    double angle = qAcos(line.dx() / line.length());
    if (line.dy() >= 0) angle = 2.0 * M_PI - angle;

    int arrowSize = 20;
    QPointF destArrowP1 = m_paNode.node.p2 + QPointF(qSin(angle - M_PI / 3) * arrowSize, qCos(angle - M_PI / 3) * arrowSize);
    QPointF destArrowP2 = m_paNode.node.p2 + QPointF(qSin(angle - M_PI + M_PI / 3) * arrowSize, qCos(angle - M_PI + M_PI / 3) * arrowSize);

    pa->drawLine(QLineF(destArrowP1, m_paNode.node.p2));
    pa->drawLine(QLineF(destArrowP2, m_paNode.node.p2));
#else
    QLineF line(m_paNode.node.p1, m_paNode.node.p2);
    pa->drawLine(line);

    double arrowHeadLength = 15.0;
    double arrowHeadWidth = 8.0;
    double angle = std::atan2(-line.dy(), line.dx());

    QPointF arrowP1 = m_paNode.node.p2 + QPointF(std::sin(angle + M_PI / 2) * arrowHeadWidth,
                                          std::cos(angle + M_PI / 2) * arrowHeadWidth);
    QPointF arrowP2 = m_paNode.node.p2 + QPointF(std::sin(angle - M_PI / 2) * arrowHeadWidth,
                                          std::cos(angle - M_PI / 2) * arrowHeadWidth);
    QPointF arrowP3 = m_paNode.node.p2 + QPointF(std::cos(angle) * arrowHeadLength,
                                          -std::sin(angle) * arrowHeadLength);

    QPolygonF arrowHead;
    arrowHead << arrowP1 << m_paNode.node.p2 << arrowP2 << arrowP3;

    pa->setBrush(Qt::SolidPattern);
    pa->drawPolygon(arrowHead);
#endif

}

void CustomGraphicsShapeItem::drawLine(QPainter* pa)
{
    pa->drawLine(m_paNode.node.p1, m_paNode.node.p2);
}

void CustomGraphicsShapeItem::drawPolyline(QPainter* pa)
{
    if (m_paNode.node.trackPos.size() < 2)
        return;

    QPainterPath path(m_paNode.node.trackPos[0]);
    for (size_t i = 1; i < m_paNode.node.trackPos.size(); ++i) {
        path.lineTo(m_paNode.node.trackPos[i]);
    }

    pa->drawPath(path);
}

void CustomGraphicsShapeItem::drawManualCurve(QPainter* pa)
{
    pa->setBrush(Qt::NoBrush);
    const auto& trackPos = m_paNode.node.trackPos;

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
    if (!m_capture || m_paNode.node.absoluteRect.isEmpty()) return;

    QPixmap pix = m_capture->origPixCopy(m_paNode.node.absoluteRect);
    if (pix.isNull()) return;

    pixelatedMosaic(pix, m_paNode.fuzzyMosaic);
    pa->drawPixmap(m_paNode.node.absoluteRect, pix);
}

void CustomGraphicsShapeItem::drawBlur(QPainter *pa)
{
    if (!m_capture || m_paNode.node.absoluteRect.isEmpty()) return;

    QPixmap pix = m_capture->origPixCopy(m_paNode.node.absoluteRect);
    if (pix.isNull()) return;
    smoothMosaic(pix, m_paNode.fuzzyBlur);          // 绘画多了，就稍微有点卡顿，后期可以优化一下
    pa->drawPixmap(m_paNode.node.absoluteRect, pix);
}

void CustomGraphicsShapeItem::drawSerial(QPainter *pa)
{
    pa->setPen(QPen(Qt::white, 2));
    pa->setBrush(m_paNode.brush);

    QString text;
    if (m_paNode.id == 0) {  // 序号数字
        text = QString::number(m_paNode.serialNode.number);
    } else if (m_paNode.id == 1) {  // 序号字母
        text = m_paNode.serialNode.letter;
    }

    auto& width = m_paNode.serialNode.r;
    width = qMax<int>(10, width);
    auto rt = QRect(m_paNode.node.p1, QSize(width, width));

    if (m_paNode.node.p1 != m_paNode.node.p2) {
        pa->setPen(QPen(QColor(128, 128, 128, 0.8 * 255), qMax<double>(2, width / 6.5)));  // 80% 透明的中性灰色
        pa->drawLine(rt.center(), m_paNode.node.p2);
    }

    const int r = 4;
    const double white = width / 10.0;
    pa->setPen(QPen(Qt::white, qMax<int>(2, white)));
    pa->setBrush(m_paNode.brush);
    pa->drawRoundedRect(rt, r, r);
    pa->setPen(QPen(QColor(0, 0, 0, 0.2 * 255), 2));
    pa->setBrush(Qt::NoBrush);
    int margin = white / 2;
    pa->drawRoundedRect(rt.adjusted(margin, margin, -margin, -margin), r, r);

    // 设置字体
    QFont font = pa->font();
    QFontMetrics metrics(font);

    // 设置初始字体大小为宽度的比例
    font.setPointSize(width / 2);  // 根据矩形大小设置初始字体大小
    pa->setFont(font);
    metrics = QFontMetrics(font);

    // 根据矩形区域动态调整字体大小
    while (metrics.boundingRect(rt, Qt::AlignCenter, text).width() > rt.width() ||
           metrics.boundingRect(rt, Qt::AlignCenter, text).height() > rt.height()) {
        font.setPointSize(font.pointSize() - 1);  // 减小字体大小
        pa->setFont(font);
        metrics = QFontMetrics(font);
    }

    // 设置居中绘制
    pa->setPen(QPen(Qt::white));
    pa->setBrush(Qt::NoBrush);
    pa->drawText(rt, Qt::AlignCenter, text);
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



