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
    // m_paintNode.node.p1 = node.p1;
    // m_paintNode.node.p2 = node.p2;

    m_paNode = paNode;

    // 将传入的 QRectF 转换为 Node 结构体中的 QRect
    // m_paintNode.node.pickedRect = node.pickedRect;
    // m_paintNode.node.absoluteRect = toAbsoluteRect(node.pickedRect);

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
    case ShapeType::markpen:
        drawMarkPen(pa);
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
    // 设置画笔，动态调整线条和箭头的宽度
    QPen pen(Qt::red);  // 线条颜色为红色
    pen.setWidthF(m_paNode.pen.widthF());  // 设置线宽
    pen.setJoinStyle(Qt::RoundJoin);
    pa->setPen(pen);

    // 计算线的方向
    QPointF direction = m_paNode.node.p2 - m_paNode.node.p1;
    qreal length = std::sqrt(direction.x() * direction.x() + direction.y() * direction.y());

    if (length == 0) return;  // 如果长度为 0，则不绘制

    QPointF unitDirection = direction / length;  // 单位方向向量

    // 绘制线条（箭头的线段部分）
    pa->drawLine(m_paNode.node.p1, m_paNode.node.p2 - unitDirection * pen.width() * 5); // 预留箭头空间

    // 绘制箭头
    QPainterPath arrowHead;

    // 箭头宽度和长度可以根据线宽进行调整
    qreal arrowSize = pen.width() * 3;  // 根据线宽调整箭头大小

    QPointF arrowP1 = m_paNode.node.p2 - unitDirection * pen.width() * 5;  // 箭头起点
    QPointF arrowP2 = arrowP1 + QPointF(-unitDirection.y(), unitDirection.x()) * arrowSize / 2.0;  // 箭头的左点
    QPointF arrowP3 = arrowP1 + QPointF(unitDirection.y(), -unitDirection.x()) * arrowSize / 2.0;  // 箭头的右点

    // 构建箭头形状
    arrowHead.moveTo(m_paNode.node.p2);  // 箭头的尖端
    arrowHead.lineTo(arrowP2);           // 左侧点
    arrowHead.lineTo(arrowP3);           // 右侧点
    arrowHead.closeSubpath();            // 闭合箭头

    // 填充箭头
    pa->setBrush(Qt::red);               // 设置填充颜色为红色
    pa->drawPath(arrowHead);             // 绘制箭头形状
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

// 记号笔绘画
void CustomGraphicsShapeItem::drawMarkPen(QPainter *pa)
{
    const double n = 0.3; // 透明度

    if (m_paNode.id == 0) {
        // 创建QPen并设置透明度
        pa->setBrush(Qt::NoBrush);
        QPen pen(m_paNode.pen);
        QColor penColor = pen.color();
        penColor.setAlphaF(n); // 设置透明度
        pen.setWidthF(m_paNode.pen.widthF() * 8);
        pen.setColor(penColor);  // 将颜色重新设置回笔
        pa->setPen(pen);
        pa->drawLine(m_paNode.node.p1, m_paNode.node.p2);

    } else if (m_paNode.id == 1) {

        // 创建QBrush并设置透明度
        pa->setPen(Qt::NoPen);
        QBrush brush(m_paNode.brush);
        QColor brushColor = brush.color();
        brushColor.setAlphaF(n); // 设置透明度
        brush.setColor(brushColor); // 将颜色重新设置回刷
        pa->setBrush(brush);
        pa->drawRect(m_paNode.node.absoluteRect);
    }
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



