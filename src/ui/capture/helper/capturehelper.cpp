// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2023-2024 XMuli
// SPDX-GitHub: https://github.com/XMuli/Sunny
// SPDX-Author: XMuli <xmulitech@gmail.com>

#include "capturehelper.h"
#include <QDebug>
#include <QMetaEnum>
#include <QMetaObject>
#include <QPainterPath>
#include <QPen>
#include <QCursor>
#include <QPointF>
#include <QtMath>
#include <QtGlobal>
#include <QPixmap>
#include <QPainter>
#include <QRect>
#include <QGraphicsBlurEffect>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QPainter>
#include <QScreen>
#include <QGuiApplication>
#include <QApplication>
#include <QDesktopWidget>
#include <QFontMetrics>
#include <QDebug>
#include <QTextStream>
#include <QString>
#include <QMessageBox>
#include "xtextedit.h"
#include "./paintbarhelper.h"
// #include "configmanager.h"
#include "configjson.h"

CaptureHelper::CaptureHelper(QObject *parent)
    : QObject{parent}
{

}

QRect CaptureHelper::rectFromTowPos(const QPoint &p1, const QPoint &p2)
{
    int xMin = qMin<int>(p1.x(), p2.x());
    int xMax = qMax<int>(p1.x(), p2.x());
    int yMin = qMin<int>(p1.y(), p2.y());
    int yMax = qMax<int>(p1.y(), p2.y());

    if (xMin == xMax && yMin == yMax)    // 若是重复点，则会返回 QRect(0, 0, 1, 1);
        return QRect(xMin, xMax, 0, 0);
    else
        return QRect(QPoint(xMin, yMin), QPoint(xMax, yMax));
}

QString actionTypeToString(ActionType actionType)
{
    switch (actionType) {
    case ActionType::AT_wait:
        return "AT_wait";
    case ActionType::AT_picking_custom_rect:
        return "AT_picking_custom_rect";
    case ActionType::AT_picking_detection_windows_rect:
        return "AT_picking_detection_windows_rect";
    case ActionType::AT_select_drawn_shape:
        return "AT_select_drawn_shape";
    case ActionType::AT_drawing_shap_without_text:
        return "AT_drawing_shap_without_text";
    case ActionType::AT_drawing_only_text:
        return "AT_drawing_only_text";
    case ActionType::AT_move_drawn_shape:
        return "AT_move_drawn_shape";
    case ActionType::AT_move_picked_rect:
        return "AT_move_picked_rect";
    case ActionType::AT_stretch_drawn_shape:
        return "AT_stretch_drawn_shape";
    case ActionType::AT_stretch_picked_rect:
        return "AT_stretch_picked_rect";
    default:
        return "Unknown";
    }
}

QString paintShapeTypeToString(PaintShapeType pst)
{
    switch (pst) {
    case PaintShapeType::PST_empty:
        return "PST_empty";
    case PaintShapeType::PST_rect:
        return "PST_rect";
    case PaintShapeType::PST_ellipse:
        return "PST_ellipse";
    case PaintShapeType::PST_arrow:
        return "PST_arrow";
    case PaintShapeType::PST_manual_curve:
        return "PST_manual_curve";
    case PaintShapeType::PST_marker_pen:
        return "PST_marker_pen";
    case PaintShapeType::PST_fuzzy:
        return "PST_fuzzy";
    case PaintShapeType::PST_text:
        return "PST_text";
    case PaintShapeType::PST_serial:
        return "PST_serial";
    case PaintShapeType::PST_point:
        return "PST_point";
    default:
        return "Unknown";
    }
}

// length = 3 px 之内都看作是点击的这个已存在的 检测矩形，合理误差
bool allowableRangeErrorForPoint(const QPoint &p1, const QPoint &pt, const int &length)
{
    if (qAbs(p1.x() - pt.x()) <= length &&  qAbs(p1.y() - pt.y()) <= length)
        return true;
    else
        return false;
}

bool allowableRangeErrorForLine(const QPoint &p1, const QPoint &p2, const QPoint &pt, const int &length)
{
    if (p1 == p2) return false;

    QRect rect;
    if (p1.x() == p2.x() && p1.y() != p2.y()) {          // vertical
        rect = QRect(p1.x() - length, qMin(p1.y(), p2.y()), length * 2, qAbs(p1.y() - p2.y()));
    } else if (p1.x() != p2.x() && p1.y() == p2.y()) {   // horizontal
        rect = QRect(qMin(p1.x(), p2.x()), p1.y() - length, qAbs(p1.x() - p2.x()), length * 2);
    } else if (p1.x() != p2.x() && p1.y() != p2.y()) {   // incline
        qDebug() << "倾斜矩形，遇到时候时候再来完善";
        return false;
    }

    return rect.contains(pt);
}

bool allowableRangeErrorForLine(const QLine &line, const QPoint &pt, const int &length)
{
    return allowableRangeErrorForLine(line.p1(), line.p2(), pt, length);
}

MyOrientationType containsForRect(const QRect &rect, const QPoint &pt)
{
    if (!rect.isEmpty()) {
        if (rect.contains(pt, true)) {
            return MyOrientationType::OT_internal;
        } else {
            if (rect.top() <= pt.y() && pt.y() <= rect.bottom() && pt.x() <= rect.left()) {           // 仅左侧中间
                return MyOrientationType::OT_left;
            } else if (rect.left() <= pt.x() && pt.x() <= rect.right() && pt.y() <= rect.top()) {     // 仅上面中间
                return MyOrientationType::OT_top;
            } else if (rect.top() <= pt.y() && pt.y() <= rect.bottom() && pt.x() >= rect.right()) {   // 仅右侧中间
                return MyOrientationType::OT_right;
            } else if (rect.left() <= pt.x() && pt.x() <= rect.right() && pt.y() >= rect.bottom()) {   // 仅下面中间
                return MyOrientationType::OT_bottom;
            } else if (pt.x() < rect.left() && pt.y() < rect.top()) {     // 左上角
                return MyOrientationType::OT_topLeft;
            } else if (pt.x() > rect.right() && pt.y() < rect.top()) {    // 右上角
                return MyOrientationType::OT_topRight;
            } else if (pt.x() < rect.left() && pt.y() > rect.bottom()) {    // 左下角
                return MyOrientationType::OT_bottomLeft;
            } else if (pt.x() > rect.right() && pt.y() > rect.bottom()) {    // 右下角
                return MyOrientationType::OT_bottomRight;
            } else {
                return MyOrientationType::OT_empty;
            }
        }
    }

    return MyOrientationType::OT_empty;
}

QRect largestRect(const QRect &rect, const QPoint &pt)
{
    return largestRect(rect.topLeft(), rect.bottomRight(), pt);
}

QRect largestRect(const QPoint &p1, const QPoint &p2, const QPoint &pt)
{
    // fix: #26 linux 中 debug，release, 使用 qMin(qMin, x) 这中形式会返回错误数值；
//    const int& left = qMin(qMin(p1.x(), p2.x()), pt.x());
//    const int& right = qMax(qMax(p1.x(), p2.x()), pt.x());
//    const int& top = qMin(qMin(p1.y(), p2.y()), pt.y());
//    const int& bottom = qMax(qMax(p1.y(), p2.y()), pt.y());

    const int& left = std::min({p1.x(), p2.x(), pt.x()});
    const int& right = std::max({p1.x(), p2.x(), pt.x()});
    const int& top = std::min({p1.y(), p2.y(), pt.y()});
    const int& bottom = std::max({p1.y(), p2.y(), pt.y()});
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

QRect largestRect(const QPoint &p1, const QPoint &p2)
{
    int left = qMin(p1.x(), p2.x());
    int right = qMax(p1.x(), p2.x());
    int top = qMin(p1.y(), p2.y());
    int bottom = qMax(p1.y(), p2.y());

    return QRect(QPoint(left, top), QPoint(right, bottom));
}

void stretchRect(QRect &rect, const QPoint &pt, const MyOrientationType &type)
{
    if (type == MyOrientationType::OT_internal) {
    } else if (type == MyOrientationType::OT_left) {
        const int& length = pt.x() - rect.left();
        rect.setLeft(rect.left() + length);
    } else if (type == MyOrientationType::OT_top) {
        const int& length = pt.y() - rect.top();
        rect.setTop(rect.top() + length);
    } else if (type == MyOrientationType::OT_right) {
        const int& length = pt.x() - rect.right();
        rect.setRight(rect.right() + length);
    } else if (type == MyOrientationType::OT_bottom) {
        const int& length = pt.y() - rect.bottom();
        rect.setBottom(rect.bottom() + length);
    } else if (type == MyOrientationType::OT_topLeft) {
        const auto& tPos = pt - rect.topLeft();
        rect.setTopLeft(rect.topLeft()  + tPos);
    } else if (type == MyOrientationType::OT_topRight) {
        const auto& tPos = pt - rect.topRight();
        rect.setTopRight(rect.topRight()  + tPos);
    } else if (type == MyOrientationType::OT_bottomRight) {
        const auto& tPos = pt - rect.bottomRight();
        rect.setBottomRight(rect.bottomRight()  + tPos);
    } else if (type == MyOrientationType::OT_bottomLeft) {
        const auto& tPos = pt - rect.bottomLeft();
        rect.setBottomLeft(rect.bottomLeft()  + tPos);
    } else {
        qDebug() << "stretchRect is empty?";
    }
}


void ensurePositiveSize(QRect &rect)
{
    int x = rect.left();
    int y = rect.top();
    int width = rect.width();
    int height = rect.height();

    if (width < 0) {
        x += width;
        width = qAbs(width);
    }

    if (height < 0) {
        y += height;
        height = qAbs(height);
    }

    rect = QRect(QPoint(x, y), QSize(width, height));
}


// 当前使用者:当前是拉伸窗口时，放widget/height为负数时候，确保 paintBtnsBar 能显示在正确的位置上
QRect toAbsoluteRect(const QRect &rect)
{
    QRect ret(rect);

    if (rect.width() < 0 || rect.height() < 0)
        ret = largestRect(rect.topLeft(), rect.bottomRight());

    return ret;
}

// isFinishScreenShot: true-完成截图操作，将要保存
void drawShape(const PaintNode &paintNode, QGraphicsScene* scene, const bool &isFinishScreenShot)
{
    static int z = 1;
    if (paintNode.pst == PaintShapeType::PST_rect) {

        const auto& rect = largestRect(paintNode.node.p1, paintNode.node.p2);
        QGraphicsRectItem* item = new QGraphicsRectItem();
        // rectItem->setFlags(QGraphicsItem::ItemIsMovable         //可移动
        //                    | QGraphicsItem::ItemIsSelectable    //可选中
        //                    | QGraphicsItem::ItemIsFocusable);   //可以获得焦点
        item->setRect(rect);

        if (paintNode.id == 0) {
            item->setPen(paintNode.pen);
            item->setBrush(Qt::NoBrush);
        } else if (paintNode.id == 1) {
            item->setPen(Qt::NoPen);
            item->setBrush(paintNode.pen.color());
        }

        scene->addItem(item);

    } else if (paintNode.pst == PaintShapeType::PST_ellipse) {

        const auto& rect = largestRect(paintNode.node.p1, paintNode.node.p2);
        QGraphicsEllipseItem* item = new QGraphicsEllipseItem();
        // rectItem->setFlags(QGraphicsItem::ItemIsMovable         //可移动
        //                    | QGraphicsItem::ItemIsSelectable    //可选中
        //                    | QGraphicsItem::ItemIsFocusable);   //可以获得焦点
        item->setRect(rect);

        if (paintNode.id == 0) {
            item->setPen(paintNode.pen);
            item->setBrush(Qt::NoBrush);
        } else if (paintNode.id == 1) {
            item->setPen(Qt::NoPen);
            item->setBrush(paintNode.pen.color());
        }

        scene->addItem(item);
    } else if (paintNode.pst == PaintShapeType::PST_arrow) {
        // view.setPen(paintNode.pen);
        // view.setBrush(Qt::NoBrush);

        // if (paintNode.id == 0) {
        //     drawArrow(view, paintNode.node.p1, paintNode.node.p2);
        // } else if (paintNode.id == 1) {
        //     view.drawLine(paintNode.node.p1, paintNode.node.p2);
        // } else if (paintNode.id == 2) {
        // }

    } else if (paintNode.pst == PaintShapeType::PST_manual_curve) {
        // view.setPen(paintNode.pen);
        // view.setBrush(Qt::NoBrush);
        // const auto& trackPos = paintNode.node.trackPos;

        // // 绘制平滑的轨迹
        // if (trackPos.size() >= 2) {
        //     QPainterPath path;
        //     path.moveTo(trackPos[0]);

        //     for (int i = 1; i < trackPos.size(); ++i) {
        //         int n = trackPos.size();
        //         QPointF p0 = i == 1 ? trackPos[0] : trackPos[i - 2];
        //         QPointF p1 = trackPos[i - 1];
        //         QPointF p2 = trackPos[i];
        //         QPointF p3 = (i == n - 1) ? p2 : trackPos[i + 1];

        //         // 计算三次样条曲线控制点
        //         QPointF ctrl1 = p1 + (p2 - p0) / 6.0;
        //         QPointF ctrl2 = p2 - (p3 - p1) / 6.0;

        //         path.cubicTo(ctrl1, ctrl2, p2);
        //     }

        //     view.drawPath(path);
        // }

//        // 绘制原始点
//        for (const auto& point : trackPos)
//            pa.drawPoint(point);

    } else if (paintNode.pst == PaintShapeType::PST_marker_pen) {

        // const QColor blackCover(0, 0, 0, 0.3 * 255);
        // QColor color = paintNode.brush.color();
        // color.setAlpha(0.3 * 255);

        // if (paintNode.id == 0) {
        //     QPen pen(paintNode.pen);
        //     pen.setWidth(paintNode.markerPenWidth);
        //     pen.setColor(color);
        //     view.setPen(pen);
        //     view.setBrush(Qt::NoBrush);
        //     view.drawLine(paintNode.node.p1, paintNode.node.p2);

        //     pen.setColor(blackCover);
        //     view.setPen(pen);
        //     view.drawLine(paintNode.node.p1, paintNode.node.p2);
        // } else if (paintNode.id == 1) {
        //     view.setPen(Qt::NoPen);
        //     view.setBrush(color);
        //     view.drawRect(largestRect(paintNode.node.p1, paintNode.node.p2));
        //     view.setBrush(blackCover);
        //     view.drawRect(largestRect(paintNode.node.p1, paintNode.node.p2));
        // }

    } else if (paintNode.pst == PaintShapeType::PST_fuzzy) {
        /* 绘画马赛克/毛玻璃功能思路:
         * 1. Mouse Press + drawing_shap(mosaic) 条件下,保存此刻整个屏幕的截图，备用
         * 2. Mouse Move/Release 时刻，都通过深拷贝 pix = m_mosaicPix.copy(rect) 获取局部元素
         * 3. 按照不同选项，进行 pixelatedMosaic / smoothMosaic 处理， 然后保存到成员变量 m_paintNode.pixmap = pix; 中
         * 4. 在 Mouse Release时刻，确定最终完成 rect 范围(move 时其实也是实时确定); 进行 m_redo.push_back(m_paintNode) +  m_paintNode.pixmap = QPixmap(); 归为等操作
         * 5. 就可以在函数中，直接进行绘画即可
         */
        // const auto& rect = largestRect(paintNode.node.p1, paintNode.node.p2);
        // if (!paintNode.pixmap.isNull() && rect.isValid())
        //     view.drawPixmap(rect, paintNode.pixmap);

    } else if (paintNode.pst == PaintShapeType::PST_text) {
        // nothing, 在外面 showCreatorRichText() 处理了， 绘画图片感觉也可以参考; 以及 btnUndo(), btnRedo() 中实现隐藏和展示
//        if (!paintNode.xTextEdit) return;
//        paintNode.xTextEdit->setVisible(paintNode.xTextEditShow);

        // const XTextEdit* edit = paintNode.xTextEdit;
        // if (isFinishScreenShot && edit) {

        //     QTextDocument* doc = edit->document();
        //     QImage image(doc->size().toSize(), QImage::Format_ARGB32_Premultiplied);
        //     image.fill(Qt::transparent); // 设置背景为透明
        //     QPainter tPa(&image);
        //     doc->drawContents(&tPa);
        //     tPa.end();

        //     const QPoint& topLeft = edit->mapToParent(QPoint(0,0));
        //     const QRect rect(topLeft, image.size());
        //     view.drawImage(rect, image);

        //     // static int i = 0;
        //     // image.save(QString("D:/textedit_%1.png").arg(i++));
        //     // qDebug() << "--->" << edit->rect() << doc->size() << image.rect() << rect << edit->toPlainText()
        //     //          << edit->mapToParent(QPoint(0,0))
        //     //          << edit->mapToGlobal(QPoint(0,0));
        // }
    } else if (paintNode.pst == PaintShapeType::PST_serial) {
        // QString str;
        // if (paintNode.id == 0) {
        //     str = QString::number(paintNode.serialNode.number);
        // } else if (paintNode.id == 1) {
        //     str = paintNode.serialNode.letter;
        // }

        // QFont font(view.font());
        // font.setPointSize(15);
        // view.setFont(font);

        // const QFontMetrics fm(view.fontMetrics());
        // QRect boundingRect = fm.boundingRect(str);
        // const int& width = qMax<int>(boundingRect.width(), boundingRect.height());
        // boundingRect.setSize(QSize(width, width));
        // boundingRect.moveCenter(paintNode.node.p2);
        // const int margin = qMax<int>(width / 6, 4);
        // const QRect adjustRt = boundingRect.adjusted(-margin, -margin, margin, margin);

        // view.setPen(/*paintNode.pen*/ QPen(Qt::white, 2));
        // view.setBrush(paintNode.brush);
        // view.drawRect(adjustRt);
        // view.setPen(/*paintNode.pen*/ QPen(Qt::white, 2));
        // view.drawText(boundingRect, Qt::AlignCenter, str);

    } else if (paintNode.pst == PaintShapeType::PST_point) {
        // view.setPen(paintNode.pen);
        // view.setBrush(Qt::NoBrush);
        // view.drawPoint(QCursor::pos());  // 设置延长几秒钟比较好

    } else {
        qDebug() << "paintNode.pst is PST_empty!";
    }
}


void drawArrow(QPainter& pa, const QPoint& p1, const QPoint& p2, int arrowSize)
{
    QLineF line(p1, p2);
    if (qFuzzyCompare(line.length(), qreal(0.)))
        return;

    pa.drawLine(line);
    double angle = qAcos(line.dx() / line.length());
    if (line.dy() >= 0) angle = 2.0 * M_PI - angle;

    QPointF destArrowP1 = p2 + QPointF(qSin(angle - M_PI / 3) * arrowSize, qCos(angle - M_PI / 3) * arrowSize);
    QPointF destArrowP2 = p2 + QPointF(qSin(angle - M_PI + M_PI / 3) * arrowSize, qCos(angle - M_PI + M_PI / 3) * arrowSize);

    pa.drawLine(QLineF(destArrowP1, p2));
    pa.drawLine(QLineF(destArrowP2, p2));
}

void pixelatedMosaic(QPixmap &pixmap, const int& px)
{
    if (pixmap.isNull() || px <= 0) return;

    QImage image = pixmap.toImage(); // 将QPixmap转换为QImage以进行像素级操作
    for (int x = 0; x < image.width(); x += px) {
        for (int y = 0; y < image.height(); y += px) {
            QRect rect(x, y, px, px);

            // 确保矩形区域在图像范围内
            if (rect.right() >= image.width()) rect.setWidth(image.width() - x);
            if (rect.bottom() >= image.height()) rect.setHeight(image.height() - y);

            // 获取矩形区域的平均颜色
            QRgb averageColor = image.copy(rect).scaled(1, 1, Qt::KeepAspectRatio, Qt::SmoothTransformation).pixel(0, 0);

            // 将矩形区域填充为平均颜色
            for (int i = x; i < x + rect.width(); i++) {
                for (int j = y; j < y + rect.height(); j++) image.setPixel(i, j, averageColor);
            }
        }
    }

    pixmap = QPixmap::fromImage(image); // 将QImage转回QPixmap
}

void smoothMosaic(QPixmap &pixmap, int radius)
{
#if 0

    int tab[] = { 14, 10, 8, 6, 5, 5, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2 };
    int alpha = (radius < 1) ? 16 : (radius > 17) ? 1 : tab[radius - 1];

    QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    int width = image.width();
    int height = image.height();

    int bpl = image.bytesPerLine();
    int rgba[4];
    unsigned char* p;

    int i1 = 0;
    int i2 = 3;

    // Process each column
    for (int col = 0; col < width; col++) {
        p = image.scanLine(0) + col * 4;
        for (int i = i1; i <= i2; i++)
            rgba[i] = p[i] << 4;

        p += bpl;
        for (int j = 1; j < height; j++, p += bpl)
            for (int i = i1; i <= i2; i++)
                p[i] = (rgba[i] += ((p[i] << 4) - rgba[i]) * alpha / 16) >> 4;
    }

    // Process each row
    for (int row = 0; row < height; row++) {
        p = image.scanLine(row) + 0 * 4;
        for (int i = i1; i <= i2; i++)
            rgba[i] = p[i] << 4;

        p += 4;
        for (int j = 1; j < width; j++, p += 4)
            for (int i = i1; i <= i2; i++)
                p[i] = (rgba[i] += ((p[i] << 4) - rgba[i]) * alpha / 16) >> 4;
    }

    // Reverse process each column
    for (int col = 0; col < width; col++) {
        p = image.scanLine(height - 1) + col * 4;
        for (int i = i1; i <= i2; i++)
            rgba[i] = p[i] << 4;

        p -= bpl;
        for (int j = height - 2; j >= 0; j--, p -= bpl)
            for (int i = i1; i <= i2; i++)
                p[i] = (rgba[i] += ((p[i] << 4) - rgba[i]) * alpha / 16) >> 4;
    }

    // Reverse process each row
    for (int row = 0; row < height; row++) {
        p = image.scanLine(row) + (width - 1) * 4;
        for (int i = i1; i <= i2; i++)
            rgba[i] = p[i] << 4;

        p -= 4;
        for (int j = width - 2; j >= 0; j--, p -= 4)
            for (int i = i1; i <= i2; i++)
                p[i] = (rgba[i] += ((p[i] << 4) - rgba[i]) * alpha / 16) >> 4;
    }

    // Convert back to QPixmap
    pixmap.convertFromImage(image);

#else
    if (pixmap.isNull() || radius <= 0) return;

    radius = qMax<int>(10, radius);
    QGraphicsBlurEffect* blur = new QGraphicsBlurEffect;
    blur->setBlurRadius(radius);
    QGraphicsPixmapItem* item = new QGraphicsPixmapItem(pixmap);
    item->setGraphicsEffect(blur);

    QGraphicsScene scene;
    scene.addItem(item);

    QPainter painter(&pixmap);
    const double& DPI = qGuiApp->devicePixelRatio();
    const QRect tRt(pixmap.rect().topLeft() / DPI, pixmap.rect().size() / DPI);
    scene.render(&painter, tRt, QRectF());

    blur->setBlurRadius(radius + 2);
    // multiple repeat for make blur effect stronger
    scene.render(&painter, tRt, QRectF());
#endif

}

// 返回此时此刻的桌面截图，作为马赛克原始素材使用
QPixmap monitoredDesktopPixmap(const QRect &rect)
{
    QPixmap pixmap;
    if (rect.isValid()) {
        pixmap =  qGuiApp->primaryScreen()->grabWindow(qApp->desktop()->winId(), rect.x(), rect.y(), rect.width(), rect.height());
        qDebug() << "monitoredDesktopPixmap(), &pixmap:" << &pixmap << "pixmap:" << pixmap;
    }

    return pixmap;
}

PaintNode::PaintNode()
    : item(nullptr)
    , pst(PaintShapeType::PST_empty)
    , visible(false)
    , id(-1)
    , pointWidth(1)
    , fuzzyMosaic(10)
    , fuzzyBlur(10)
    , textStyles()
    , fontPt(10)
    , font("Segoe UI", 4)
    , editType(EditType::ET_nullptr)          // pen(Qt::red, pointWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)   Qt::NoPen
    , pen(Qt::red, pointWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)                                              // brush(Qt::red, Qt::SolidPattern)   Qt::NoBrush
    , brush(Qt::red, Qt::SolidPattern)
{
}

QString PaintNode::printfInfo()
{
    QString debugString;
    QDebug debug(&debugString);
    debug << item << textStyles << font;

    QString t1 = QString("\nitem:%1    pst:%2    visible:%3\n").arg(debugString).arg(paintShapeTypeToString(pst)).arg(visible);
    QString t2 = node.printfInfo();
    return t1 + t2;
}


XTextEdit* showCreatorRichText(const QTextDocument* doc, const QRect& rect, QWidget *w)
{
    XTextEdit* newEdit = nullptr;
    if (!doc || doc->isEmpty()) return newEdit;      //    if (paintNode.editType != EditType::ET_finish) return;
    newEdit = new XTextEdit(w);   // 改用关联或者 std::智能指针，对哦， w 作主窗口，也是已经实现了的回收； 但是会这个位置重复 new， qdebug 看下，不然会有不断地 new 照成内存泄露
    newEdit->setDocument(doc->clone());      // 最关键的一个一行，对 QTextDocument 进行 1:1 的文本拷贝

    newEdit->show();                         // 这三行的顺序不可以混
    newEdit->setFixedSize(rect.size());
    newEdit->move(rect.topLeft());
    newEdit->setReadOnly(true);
    newEdit->setFocusAble(false);

//    newEdit->setMouseTracking(false);
//    newEdit->setFocusPolicy(Qt::NoFocus);
//    newEdit->setCursor(Qt::ArrowCursor);
    static int i = 1;
    qDebug() << "=============#=====>showDrewText() i:" << i++ << "newEdit:" << newEdit;
    return newEdit;
}


void drawBorderSunny(QPainter &pa, const QRect &rt, const bool &bCorner)
{
    pa.save();
    pa.setRenderHint(QPainter::Antialiasing, true);
    QPen pen;
    const int addFixWidth = 3;
    pen.setWidth(borderWidth() + addFixWidth);
    QColor color = QColor(CJ_GET_QSTR("interface.highlight"));
    if (color == QColor("#0081FF"))
        color = QColor(14, 112, 255); // 采用更深一点的蓝色
    pen.setColor(color);
    pa.setPen(pen);
    pa.setBrush(Qt::NoBrush);

    int x1 = rt.left();
    int y1 = rt.top();
    int x2 = rt.right();
    int y2 = rt.bottom();

    const int penWidth = pen.width();
    const int cornerLength = 90;       // 四角周辅助的 ∟ 的长度
    const int maxCornerLength = 4 * cornerLength;

    if (bCorner) {   // 隐藏四个角落的特效
        if (rt.width() >= maxCornerLength && rt.height() >= maxCornerLength) {
            // hor 且补齐交叉角落的空缺的那一块
            const double& multiple = 1.34;
            QLine l1(QPoint(x1 - penWidth / 2, y1), QPoint(x1 + cornerLength * multiple, y1));
            QLine l2(QPoint(x1 - penWidth / 2, y2), QPoint(x1 + cornerLength * multiple, y2));
            QLine l3(QPoint(x2 + penWidth / 2, y1), QPoint(x2 - cornerLength * multiple, y1));
            QLine l4(QPoint(x2 + penWidth / 2, y2), QPoint(x2 - cornerLength * multiple, y2));

            // ver
            QLine l5(QPoint(x1, y1), QPoint(x1, y1 + cornerLength));
            QLine l6(QPoint(x1, y2), QPoint(x1, y2 - cornerLength));
            QLine l7(QPoint(x2, y1), QPoint(x2, y1 + cornerLength));
            QLine l8(QPoint(x2, y2), QPoint(x2, y2 - cornerLength));

            pa.drawLine(l1.translated(QPoint(0, -penWidth / 2)));
            pa.drawLine(l2.translated(QPoint(0, penWidth / 2)));
            pa.drawLine(l3.translated(QPoint(0, -penWidth / 2)));
            pa.drawLine(l4.translated(QPoint(0, penWidth / 2)));
            pa.drawLine(l5.translated(QPoint(-penWidth / 2, 0)));
            pa.drawLine(l6.translated(QPoint(-penWidth / 2, 0)));
            pa.drawLine(l7.translated(QPoint(penWidth / 2, 0)));
            pa.drawLine(l8.translated(QPoint(penWidth / 2, 0)));
        }
    }

    pen.setWidth(borderWidth());
    pa.setPen(pen);
    pa.drawRect(rt);
    pa.restore();
}

void drawBorderMacOS(QPainter &pa, const QRect &rt, int num)
{
    pa.save();
    pa.setRenderHint(QPainter::Antialiasing, false);
    pa.setBrush(Qt::NoBrush);
    QPen penWhite(QColor(255, 255, 255, 1 * 255), 1);
    penWhite.setStyle(Qt::CustomDashLine);
    penWhite.setDashOffset(0);
    penWhite.setDashPattern(QVector<qreal>() << 4 << 4 );
    penWhite.setCapStyle(Qt::FlatCap);
    pa.setPen(penWhite);
    pa.drawLine(QPoint(rt.left(), rt.top()), QPoint(rt.right(), rt.top()));
    pa.drawLine(QPoint(rt.left(), rt.top()), QPoint(rt.left(), rt.bottom()));
    pa.drawLine(QPoint(rt.left(), rt.bottom()), QPoint(rt.right(), rt.bottom()));
    pa.drawLine(QPoint(rt.right(), rt.top()), QPoint(rt.right(), rt.bottom()));

    QPen penBlack(penWhite);
    penBlack.setColor(QColor(0, 0, 0, 1 * 255));
    penBlack.setDashOffset(4);
    pa.setPen(penBlack);
    pa.drawLine(QPoint(rt.left(), rt.top()), QPoint(rt.right(), rt.top()));
    pa.drawLine(QPoint(rt.left(), rt.top()), QPoint(rt.left(), rt.bottom()));
    pa.drawLine(QPoint(rt.left(), rt.bottom()), QPoint(rt.right(), rt.bottom()));
    pa.drawLine(QPoint(rt.right(), rt.top()), QPoint(rt.right(), rt.bottom()));

    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
    rt.getCoords(&x1, &y1, &x2, &y2);

    QVector<QPoint> ver = { QPoint(x1, y1), QPoint(x2, y1), QPoint(x1, y2), QPoint(x2, y2),
                           QPoint((x1 + x2) / 2.0, y1),
                           QPoint((x1 + x2) / 2.0, y2),
                           QPoint(x1, (y1 + y2) / 2.0),
                           QPoint(x2, (y1 + y2) / 2.0) };

    pa.setPen(QPen(Qt::white, 1.5));
    pa.setBrush(QColor(146, 146, 146, 1 * 255));
    QPoint offsetPos(6, 6);  // 边框上标记点的半径
    pa.setRenderHint(QPainter::Antialiasing, true);

    for (int i = 0; i < num; ++i)
        pa.drawEllipse(ver[i], offsetPos.x(), offsetPos.y());

    pa.restore();
}

void drawBorderDeepin(QPainter &pa, const QRect &rt, int num)
{
    pa.save();
//    pa.setRenderHint(QPainter::Antialiasing, true);
    pa.setPen(QPen(QColor(14, 112, 255), borderWidth()));
    pa.setBrush(Qt::NoBrush);
    pa.drawRect(rt);

    pa.setPen(Qt::NoPen);

    QIcon icon(":/resources/icons/border_effect/dde/board_circle.svg");
    const int radius = 6;
    QPixmap pixmap = icon.pixmap(QSize(radius, radius) * 4);
    pixmap.setDevicePixelRatio(qApp->devicePixelRatio());

    QPoint offsetPos(radius * 2, radius * 2 ) ;
    pa.drawPixmap(rt.topLeft() - offsetPos, pixmap);
    pa.drawPixmap(rt.topRight() - offsetPos, pixmap);
    pa.drawPixmap(rt.bottomLeft() - offsetPos, pixmap);
    pa.drawPixmap(rt.bottomRight() - offsetPos, pixmap);

    if (num == 8) {
        int x1 = 0;
        int y1 = 0;
        int x2 = 0;
        int y2 = 0;

        rt.getCoords(&x1, &y1, &x2, &y2);
        pa.drawPixmap(QPoint((x1 + x2) / 2, y1) - offsetPos, pixmap);
        pa.drawPixmap(QPoint((x1 + x2) / 2, y2) - offsetPos, pixmap);
        pa.drawPixmap(QPoint(x1, (y1 + y2) / 2) - offsetPos, pixmap);
        pa.drawPixmap(QPoint(x2, (y1 + y2) / 2) - offsetPos, pixmap);
    }
    pa.restore();
}

void drawBorder(QPainter &pa, const QRect &rt, int num)
{
    const auto& style  = CJ_GET_QSTR("interface.style");
    if (style == "Concise") {
        drawBorderSunny(pa, rt, false);
    } else if (style == "Sunny") {
        drawBorderSunny(pa, rt, true);
    } else if (style == "Mac") {
        drawBorderMacOS(pa, rt, num);
    } else if (style == "Deepin") {
        drawBorderDeepin(pa, rt, num);
    } else {
        qDebug() << "other empty border style!";
    }
}


void drawCrosshair(QPainter &pa, const QPoint &pt, const QRect &vdRt) {
    const bool& bDraw = CJ_GET("interface.crosshair_show");
    if (!bDraw) return;

    pa.save();
    pa.setRenderHint(QPainter::Antialiasing, true);

    // 获取颜色和宽度配置
    QColor crosshairColor = QColor(CJ_GET_QSTR("interface.crosshair"));
    int crosshairWidth = CJ_GET("interface.crosshair_width").get<int>();

    // 定义十字线
    const QLine l1(vdRt.left(), pt.y(), vdRt.right(), pt.y());
    const QLine l2(pt.x(), vdRt.top(), pt.x(), vdRt.bottom());

    // 使用 XOR 模式绘制底线
    QPen xorPen(Qt::black); // 可以是黑色或白色，XOR 模式会自动调整
    xorPen.setWidth(crosshairWidth + 2); // 较宽的底线
    pa.setPen(xorPen);
    pa.setCompositionMode(QPainter::RasterOp_SourceXorDestination);
    pa.drawLine(l1);
    pa.drawLine(l2);

    // 恢复正常绘图模式
    pa.setCompositionMode(QPainter::CompositionMode_SourceOver);

    // 绘制彩色线条
    QPen colorPen(crosshairColor, crosshairWidth);
    pa.setPen(colorPen);
    pa.drawLine(l1);
    pa.drawLine(l2);

    pa.restore();
}


QString Node::printfInfo()
{
    QString t1 = QString("p1(%1, %2) p2(%3, %4) p3(%5, %6) pt(%7, %8)")
                    .arg(p1.x()).arg(p1.y())
                    .arg(p2.x()).arg(p2.y())
                    .arg(p3.x()).arg(p3.y())
                    .arg(pt.x()).arg(pt.y());

    QString t2 = QString("pickedRect(%1, %2, %3 * %4) absoluteRect(%5, %6, %7 * %8)\n\n")
                    .arg(pickedRect.x()).arg(pickedRect.y()).arg(pickedRect.width()).arg(pickedRect.height())
                    .arg(absoluteRect.x()).arg(absoluteRect.y()).arg(absoluteRect.width()).arg(absoluteRect.height());

    return t1 + t2;
}

QString SerialNode::printfInfo()
{
    QString str;
    QDebug debug(&str);
    debug << "number:" << number << "letter:" << letter << "r:" << r << "background:" << background;
    return str;
}

// 新的实现部分-----------------------------
QScreen *currentScreen(const QPoint &pos)
{
    QScreen* scrn = qGuiApp->screenAt(pos);

#if defined(Q_OS_MACOS)
    // In macos, mouse position at the bottom or right edge of the screen will crash
    if (!scrn && (pos.x() >= m_vdRect.right() || pos.y() >= m_vdRect.bottom()))
        scrn = qGuiApp->screenAt(m_vdRect.bottomRight() - QPoint(1, 1));
#endif

    //if (!scrn) curScrn = qGuiApp->primaryScreen();
    if (!scrn) {
        QMessageBox::warning(nullptr, "ScreenShot::currentScreen", "Gets that the current screen is empty!");
        qDebug() << "Gets that the current screen is empty";
    }
    qDebug() << "----------->scrn:" << scrn << pos;

    return scrn;
}
