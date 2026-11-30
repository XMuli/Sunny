#include "capture.h"
#include "./helper/ui_capture_log_dlg.h"
#include <QVBoxLayout>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QApplication>
#include <QGuiApplication>
#include <QDesktopWidget>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPainter>
#include <QString>
#include <QTimer>
#include <QDebug>
#include <QIcon>
#include <QToolTip>
#include <QMessageBox>
#include <QClipboard>
#include <QDateTime>
#include <QFileDialog>
#include <QCursor>
#include <QFont>
#include <QShortcut>
#include <QTextCharFormat>
#include <QKeySequence>
#include <QCursor>
#include <QThread>
#include <QElapsedTimer>
#include <QGraphicsProxyWidget>
#include <QProcess>
#include "configjson.h"
#include "item/axesitem.h"
#include "helper.h"
#include "item/customgraphicsshapeitem.h"
#include "item/graphicstextitem.h"
#include "pin/pinwidget.h"
// #include "ntscrollwin.h"

Capture::Capture(QWidget *parent)
    : QWidget(parent)
    , ui_logDlg(new Ui::CaptureLogDlg)
    , m_view(new ZGraphicsView(this))
    , m_scene(new QGraphicsScene(this))
    , m_garyItem(nullptr)
    , m_imgTransItem(new QGraphicsPixmapItem())
    , m_borderItem(nullptr)
    , m_crosshairItem(nullptr)
    , m_item(nullptr)
    , m_bar(new ToolBar(this))
    , m_colorLens(new ColorLens(this))
    , m_screens(qGuiApp->screens())
    , m_mainScrn(qGuiApp->primaryScreen())  // 使用 this 为父对象，则用后面可解透明效果 m_bar->setStyleSheet("background-color: white;");
    , m_vdRect(m_mainScrn->virtualGeometry())
    , m_pickRt(0, 0, 1, 1)
    , m_bFistUse(false)
    , m_bAutoDetectRect(false)
    , m_stretchPickedRectOrieType(MyOrientationType::OT_empty)
    , m_actType(ActionType::AT_picking_detection_windows_rect)  // AT_picking_detection_windows_rect   AT_picking_custom_rect
{
    initUI();
    initConnect();
    setGrayCoverPixmap();
    setColorLensVisible();

    // 图片翻译显示一张图片在上面, 要在 setGrayCoverPixmap() 初始化后再初始化，因为 z 序原因
    // m_imgTransItem  = new QGraphicsPixmapItem();
    m_scene->addItem(m_imgTransItem);
    m_imgTransItem->setZValue(m_garyItem->zValue() + 3);                                     // 确保遮盖层位于背景图项上方: 标准 z = m_bakgPixItem->zValue() + 1; 这里 -1 代替，因为是 -2 开始
    m_imgTransItem->setFlag(QGraphicsItem::ItemIsSelectable, false);   // 禁用选择功能（可选）
    m_imgTransItem->setVisible(false);

    // 检查系统平台和主题，并设置亮色背景
#if defined(Q_OS_LINUX)
    isDarkThemeChangeQss();
#endif

    // m_view->setMouseTracking(m_actType == ActionType::AT_picking_detection_windows_rect);
}

Capture::~Capture()
{
    qInfo() << "------~Capture()";
    // m_view + m_scene: The view and scene are managed by the parent, no need to delete explicitly
    preDestruction();
}

void Capture::startEnumWindowsRect()
{
    const int algorithm = CJ_GET("interface.auto_detect_windows.algorithm").get<int>();
    if (algorithm == 2) return;

    // 获取截图主窗口的自身 hwnd
    CrossHwnd osHwnd;
    QElapsedTimer timer;
    timer.start();

#if defined(Q_OS_WIN)
    HWND hWnd = reinterpret_cast<HWND>(winId());
    osHwnd.ntHWnd = hWnd;

    // 获取主窗口句柄
    if (algorithm == 0) enumWindowsRect(m_rectNodes, osHwnd); // 传统枚举窗口遍历;
    else if (algorithm == 1) uiaTree(m_rectNodes, osHwnd);            // uia 遍历;

#elif defined(Q_OS_LINUX)
    enumWindowsRect(m_rectNodes, osHwnd); // 传统枚举窗口遍历
#elif defined(Q_OS_MAC)
#endif

    qDebug() << "PrintWindowDetails 执行耗时:" << timer.elapsed() << "毫秒";

    // int i = 0;
    // for (const auto& it : m_rectNodes) {
    //     quintptr decimalValue = reinterpret_cast<quintptr>(it.ntHWnd);
    //     QString t1 = QString("ntHWnd:[0x%1, %2] ntPocessId:[0x%3, %4]").arg(decimalValue, 0, 16).arg(decimalValue).arg(it.ntPocessId, 0, 16).arg(it.ntPocessId);
    //     QString t2 = QString("rect(%1, %2, %3 * %4) relativelyRect(%5, %6, %7 * %8)")
    //                     .arg(it.rect.left).arg(it.rect.top).arg(it.rect.width).arg(it.rect.height)
    //                     .arg(it.relativelyRect.left).arg(it.relativelyRect.top).arg(it.relativelyRect.width).arg(it.relativelyRect.height);
    //     QString t3 = QString("exeName:[%1] title:[%2]").arg(QString::fromStdWString(it.exeName)).arg(QString::fromStdWString(it.title));
    //     QString t4 = QString("className:[%1] procPath:[%2]").arg(QString::fromStdWString(it.className)).arg(QString::fromStdWString(it.procPath));
    //     QString t5 = QString("controlType:[%1] notes[%2]").arg(it.controlType).arg(QString::fromStdWString(it.notes));
    //     qDebug() << "i:" << i++ << Qt::endl << t1 << Qt::endl << t2 << Qt::endl << t3 << Qt::endl
    //              << t4 << Qt::endl << t5 << Qt::endl;
    // }

    rectNodesMapFromGlobal();
    firstRectNodesAssignmentNode();
    setGrayCoverPixmap();
    // update();
}

ActionType Capture::actionType() const
{
    return m_actType;
}


void Capture::onMousePressEvent(QMouseEvent *e)
{
    // qInfo() << "------onMousePressEvent()";
    dealMouseButton(e);
    dealMousePress(e);
    setDrawCrosshair();
    updateView(e);
}

void Capture::onMouseReleaseEvent(QMouseEvent *e)
{
    // qInfo() << "------onMouseReleaseEvent()";
    dealMouseButton(e);
    dealMouseRelease(e);
    showCustomWidget(m_bar);
    setDrawCrosshair();
    updateView(e);
}

void Capture::onMouseMoveEvent(QMouseEvent *e)
{
    // qInfo() << "------onMouseMoveEvent()";
    dealMouseButton(e);
    dealMouseMove(e);
    showCustomWidget(m_bar);
    setColorLensVisible();
    setDrawCrosshair();
    updateView(e);
}

void Capture::onMouseDoubleClickEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        onCopy();
    } else if (e->button() == Qt::RightButton) {
    } else if (e->button() == Qt::MiddleButton) {
    }

}

void Capture::onKeyReleaseEvent(QKeyEvent *e)
{
    // qInfo() << "------Capture::onKeyReleaseEvent()" << e->key();

    int keyEnumValue = e->key();
    QMetaEnum keyEnum = QMetaEnum::fromType<Qt::Key>();
    QString keyName = keyEnum.valueToKey(keyEnumValue);
    qDebug() << "e->key():" << keyName << keyEnumValue << e->text();
    if (e->key() == Qt::Key_Escape) {
        // preDestruction();
        close();
        e->accept();
        // hide() 和 close() 区别: https://stackoverflow.com/questions/39407564
        // 销毁再不会有问题,由单例改写为 new 形式了。排查：1. tray 有关，改用 qpushbutton 和 close即可； 2.单例有关，该市建议修改为 new 指针的比较合适
    } else if (e->key() == Qt::Key_Tab) {
        e->ignore(); // fix: tab 会导致焦点转移;在这里面处理则点击两次 tab 才会响应一次，改为到继承到 keyReleaseEvent（） override 中去响应
        return;      // 必须要有
    }

    adjustPickedRect(e);
    QWidget::keyReleaseEvent(e);
}

void Capture::onWheelEvent(QWheelEvent *e)
{
    qInfo() << "------onWheelEvent()";
    // Note: On X11 this value is driver specific and unreliable, use angleDelta() instead
    // QPoint numPixels = e->pixelDelta();
    QPoint degrees = e->angleDelta() / 8;
    if (degrees.isNull()) return;
    QPoint step = degrees / 15;
    const int& stepY = step.y() > 0 ? 1 : -1;

    if (m_actType == ActionType::AT_drawing_shap_without_text) {  // 马赛克，文字，序号，都不是文字变粗

        if (m_paintNode.pst == PaintShapeType::PST_fuzzy) {    // 马赛克的模糊程度
            int fuzzy = 6;
            const int min = 3;
            const int max = 24;
            fuzzy = m_paintNode.id == 0 ? m_paintNode.fuzzyBlur : m_paintNode.fuzzyMosaic;
            fuzzy += stepY;
            fuzzy = qBound<int>(min, fuzzy, max);

            m_paintNode.id == 0 ? m_paintNode.fuzzyBlur = fuzzy : m_paintNode.fuzzyMosaic = fuzzy;
            // qDebug() << "----11-->" << m_paintNode.id << m_paintNode.fuzzyBlur << m_paintNode.fuzzyMosaic;
            emit sigBottomBarUIChanged(BottomBarOtherData(PaintType::PT_fluzzy, m_paintNode.id, m_paintNode.fuzzyBlur, m_paintNode.fuzzyMosaic));
        } else if (m_paintNode.pst == PaintShapeType::PST_serial) {    // 序号的

            auto& width = m_paintNode.serialNode.r;
            width = qMax<int>(10, width + stepY);

        } else {
            int width = -1;
            const int min = 1;
            const int max = 1000;
            width = m_paintNode.pen.width();
            width += stepY;
            width = qBound<int>(min, width, max);
            m_paintNode.pen.setWidthF(width);

            static int id = -1;
            if (width <= 4) {
                id = 0;
            } else if (4 < width && width <= 10) {
                id = 1;
            } else if (10 < width) {
                id = 2;
            }

            // qDebug() << "@@-->" << id;
            m_bar->setPenWidthPoint(id);
            // emit m_bar->sigBottomBar(BottomBarData(PaintType::PT_point, id, true, nullptr, nullptr)); // 实际只有 id 被使用到了
        }

        updateLastShapeItem();

    } else if (m_actType == ActionType::AT_drawing_only_text) {

        GraphicsTextItem* text = nullptr;
        if (m_redo.size() > 0 && m_redo.back().pst == PaintShapeType::PST_text) {
            GraphicsTextItem* textItem = static_cast<GraphicsTextItem*>(m_redo.back().item); // 判断最后一个是否是 text 且没有填写任何内容？
            if (textItem)   text = textItem;  // 无论里面是否有文字，只要是  GraphicsTextItem 就行
        }

        if (!text) return;
        int width = -1;
        const int min = 1;
        const int max = 10000;
        const auto& da = m_bar->da();
        width = m_paintNode.fontPt;
        width += stepY;
        width = qBound<int>(min, width, max);
        m_paintNode.fontPt = width;

        autoCurScrnScaleFontPoint(text->pos());
        text->setTextFont(m_paintNode.font);

        emit sigFontPtChanged(m_paintNode.fontPt); // 外面改变了 字体大小，需要告知同步回去，也是需要对应UI做出改变
    }

    e->accept();
}

void Capture::onCloseEvent(QCloseEvent *e)
{
    qInfo() << "------onCloseEvent()";
}

void Capture::onTopBar(const TopBarData &date)
{
    qDebug() << "----------->1 onBottomBar()";
    // static PaintType s_type;
    auto& type = date.type;
    if (date.tb->isCheckable()) {
        m_view->setMouseTracking(true);

        if (m_bar->dectTopBtnHasChecked()) {
            m_actType = ActionType::AT_drawing_shap_without_text; // 结合能够被按下的，默认假设为此，若是 text 下面单独赋值

            setCursor(Qt::PointingHandCursor);
            if (type == PaintType::PT_rectangle) {         m_paintNode.pst = PaintShapeType::PST_rect;
            } else if (type == PaintType::PT_ellipse) {    m_paintNode.pst = PaintShapeType::PST_ellipse;
            } else if (type == PaintType::PT_arrow) {      m_paintNode.pst = PaintShapeType::PST_arrow;
            } else if (type == PaintType::PT_pencil) {     m_paintNode.pst = PaintShapeType::PST_manual_curve;
            } else if (type == PaintType::PT_marker_pen) { m_paintNode.pst = PaintShapeType::PST_marker_pen;
            } else if (type == PaintType::PT_fluzzy) {     m_paintNode.pst = PaintShapeType::PST_fuzzy;
            } else if (type == PaintType::PT_text) {
                m_paintNode.pst = PaintShapeType::PST_text;
                m_actType = ActionType::AT_drawing_only_text; // 其它都默认是 ActionType::AT_drawing_shap_without_text， 故特殊，需要补一下
                // setCursor(Qt::IBeamCursor);
            } else if (type == PaintType::PT_serial) { m_paintNode.pst = PaintShapeType::PST_serial;
            } else { m_paintNode.pst = PaintShapeType::PST_empty;
            }

            // if (s_type == type)
                // updateLastShapeItem();  // 自动切换形状
            // s_type = type;

        } else {  // 工具绘画的全部都没有选中了
            m_actType = ActionType::AT_wait;
        }

    } else {

        if (type == PaintType::PT_scroll_capture) onScrollCapture();
        else if (type == PaintType::PT_img_translate) onImgTrans();
        else if (type == PaintType::PT_extract_text) onExtractText();
        else if (type == PaintType::PT_undo) onUndo();
        else if (type == PaintType::PT_redo) onRedo();
        else if (type == PaintType::PT_cancel) onCancel();
        else if (type == PaintType::PT_pin) onPin();
        else if (type == PaintType::PT_save) onSave();
        else if (type == PaintType::PT_copy) onCopy();

    }

    m_view->update();
    date.printfInfo();
    ui_logDlg->plainTextEdit->update();
}

void Capture::onBottomBar(const BottomBarData &da)
{
    qDebug() << "----------->2 onBottomBar()";
    if (da.dlg) {

        if (da.type == PaintType::PT_pencil || da.type == PaintType::PT_point) {
            int penWidth = 1;
            if (da.id == 0) penWidth = 1;
            else if (da.id == 1) penWidth = 4;
            else if (da.id == 2) penWidth = 10;
            m_paintNode.pen.setWidth(penWidth);

            // 这一段原理参考 from onWheelEvent()
            if (m_actType == ActionType::AT_drawing_shap_without_text)
                updateLastShapeItem();

        } else {
            m_paintNode.id = da.id;  // fix: 选中点的时候, 不能重设这个序号
            updateLastShapeItem();  // 自动切换形状
        }
    } else if (da.colorDlg) {
        const auto& col = da.colorDlg->pickedColor();

        if (da.type == PaintType::PT_text) {
            GraphicsTextItem* item = lastTextItem();
            if (!item) return;
            item->setTextColor(col);
            m_paintNode.pen.setColor(col); // 新创将text时候，初始化颜色时用
        } else {
            m_paintNode.pen.setColor(col);
            m_paintNode.brush.setColor(col);
            updateLastShapeItem();  // 自动切换形状
        }
    }        

    m_view->update();
    da.printfInfo();
    ui_logDlg->plainTextEdit->update();
}

/*!
 * \brief Capture::autoCurScrnScaleFontPoint
 * \param pt 传入当前文本编辑框的的左上角坐标
 * \see 自动将此时实际的字号（用户切换的），自动映射为当前鼠标所在显示屏幕缩放比的实际应该绘画的字号  m_paintNode.font.pointSizeF = m_paintNode.fontPt * scale
 */
void Capture::autoCurScrnScaleFontPoint(const QPointF& pt)
{
    QScreen *scrn = qGuiApp->screenAt(QPoint(pt.x(), pt.y()));
#if defined(Q_OS_MACOS)
        // In macos, mouse position at the bottom or right edge of the screen will crash
    if (!scrn && (pos.x() >= m_vdRect.right() || pos.y() >= m_vdRect.bottom()))
        scrn = qGuiApp->screenAt(m_vdRect.bottomRight() - QPoint(1, 1));
#endif
    if (!scrn) scrn = qGuiApp->primaryScreen();
    double scale = dpiScale(scrn);
    m_paintNode.font.setPointSizeF(m_paintNode.fontPt * scale);
}

void Capture::onBottomBarOther(const BottomBarOtherData &da)
{
    if (da.type == PaintType::PT_fluzzy) {
        m_paintNode.fuzzyBlur = da.fuzzyBlur;
        m_paintNode.fuzzyMosaic = da.fuzzyMosaic;
        updateLastShapeItem();
    } else if (da.type == PaintType::PT_text) {

        m_paintNode.fontPt = da.fontPt;
        m_paintNode.font = da.font;
        m_paintNode.textStyles = da.textStyles;

        qDebug() << "----------@------>" <<  m_paintNode.fontPt << m_paintNode.font;

        GraphicsTextItem *text = lastTextItem();
        if (!text) return;

        autoCurScrnScaleFontPoint(text->pos());   // 在 text->setTextFont(m_paintNode.font); 执行前一行执行
        text->setTextFont(m_paintNode.font);
        text->setTextCharFormat(m_paintNode.textStyles);
        text->setTextColor(m_paintNode.pen.color());
    }
}

void Capture::onImgTransFinshed(const QString &path)
{
    m_imgTransItem->setPixmap(path);
    m_imgTransItem->setVisible(!path.isEmpty());
    m_imgTransItem->setPos(m_pickRt.topLeft());
}

// 鼠标响应左键，中按，右键
void Capture::dealMouseButton(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
    } else if (e->button() == Qt::RightButton) {
        if (m_actType == ActionType::AT_wait)
            close();
    }
}

void Capture::dealMousePress(QMouseEvent *e)
{
    m_view->setMouseTracking(false);
    m_paintNode.node.p1 = e->pos();
    m_paintNode.node.p2 = e->pos();
    m_paintNode.node.p3 = e->pos();
    // qDebug() << "dealMousePress, m_paintNode.node:" << m_paintNode.node.printfInfo();
    // qDebug() << "dealMousePress, m_paintNode:" << m_paintNode.node.p1 << m_paintNode.node.p2 << m_paintNode.node.p3 << "pickedRect:" << m_paintNode.node.pickedRect << "absoluteRect:" << m_paintNode.node.absoluteRect;

    if (m_actType == ActionType::AT_wait) {

        const auto& orieType = containsForRect(m_pickRt.toRect(), m_paintNode.node.p1);
        setCursorShape(orieType, m_paintNode.node.p3);

        if (orieType == MyOrientationType::OT_internal) {
            m_actType = ActionType::AT_move_picked_rect;
            m_paintNode.node.pt = e->pos();
        } else {
            m_actType = ActionType::AT_stretch_picked_rect;
            m_stretchPickedRectOrieType = orieType;
            m_pickRt = largestRect(m_pickRt, m_paintNode.node.p1);
            m_paintNode.node.pickedRect = m_pickRt.toRect();
        }

    } else if (m_actType == ActionType::AT_picking_custom_rect) {

        m_view->setMouseTracking(true);
        m_bFistUse = true;

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
        m_paintNode.node.pt = e->pos();
        m_view->setMouseTracking(true);
        m_bFistUse = true;
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {

        m_paintNode.node.trackPos.clear();
        if (m_paintNode.pst == PaintShapeType::PST_manual_curve) {  // 只有这个才需要记录中间的轨迹点
            m_paintNode.node.trackPos.emplace_back(m_paintNode.node.p3);
        }

        addGraphicsShapeItem();
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {

        m_paintNode.node.pt = e->pos();

    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {
    }

    // m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
}

void Capture::dealMouseRelease(QMouseEvent *e)
{
    m_paintNode.node.p2 = e->pos();
    m_paintNode.node.p3 = e->pos();
    // qDebug() << "MouseReleaseEvent, m_paintNode.node:" << m_paintNode.node.printfInfo();
    // qDebug() << "MouseReleaseEvent, m_paintNode:" << m_paintNode.node.p1 << m_paintNode.node.p2 << m_paintNode.node.p3 << "pickedRect:" << m_paintNode.node.pickedRect << "absoluteRect:" << m_paintNode.node.absoluteRect;

    if (m_actType == ActionType::AT_wait) {

    } else if (m_actType == ActionType::AT_picking_custom_rect) {
        m_paintNode.node.pickedRect = CaptureHelper::rectFromTowPos(m_paintNode.node.p1, m_paintNode.node.p2);
        m_paintNode.node.trackPos.emplace_back(m_paintNode.node.p3);
        m_pickRt = m_paintNode.node.pickedRect;
        m_actType = ActionType::AT_wait;

        if (property("image_translate_capture").toBool()) {
            onImgTrans();
            setProperty("image_translate_capture", false);
        } else if (property("extract_text_capture").toBool()) {
            onExtractText();
            setProperty("extract_text_capture", false);
        }
    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {

        m_paintNode.node.pickedRect = CaptureHelper::rectFromTowPos(m_paintNode.node.p1, m_paintNode.node.p2);
        m_pickRt = m_paintNode.node.pickedRect;
        // 此时已经滑动和已经被按下过了，所以一定是结束的标记
        if (allowableRangeErrorForPoint(m_paintNode.node.p1, m_paintNode.node.p2))
            firstRectNodesAssignmentNode();

        m_actType = ActionType::AT_wait;

        if (property("image_translate_capture").toBool()) {
            onImgTrans();
            setProperty("image_translate_capture", false);
        } else if (property("extract_text_capture").toBool()) {
            onExtractText();
            setProperty("extract_text_capture", false);
        }

    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {
        setGraphicsShapeItem(true);
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {

        setMovePickedRect();
        setGrayCoverPixmap();
        m_actType = ActionType::AT_wait;

    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {

        stretchRect(m_paintNode.node.pickedRect, m_paintNode.node.p3, m_stretchPickedRectOrieType);
        m_pickRt = m_paintNode.node.pickedRect.normalized();
        setGrayCoverPixmap();
        m_actType = ActionType::AT_wait;
    }

    m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
    m_paintNode.node.p1 = m_paintNode.node.p2 = QPoint(); // 完成一次操作后，就重置
    m_paintNode.node.pickedRect = QRect();
    m_paintNode.node.absoluteRect = QRect();

    if (m_actType == ActionType::AT_wait)
        m_view->setMouseTracking(true);
}

void Capture::dealMouseMove(QMouseEvent *e)
{
    m_paintNode.node.p2 = e->pos();
    m_paintNode.node.p3 = e->pos();
    // qDebug() << "dealMouseMove, m_paintNode.node:" << m_paintNode.node.printfInfo();
    // qDebug() << "dealMouseMove, m_paintNode:" << m_paintNode.node.p1 << m_paintNode.node.p2 << m_paintNode.node.p3 << "pickedRect:" << m_paintNode.node.pickedRect << "absoluteRect:" << m_paintNode.node.absoluteRect;

    // const auto& orieType = containsForRect(m_paintNode.node.pickedRect, m_paintNode.node.p3);
    // setCursorShape(orieType, m_paintNode.node.p3);

    if (m_actType == ActionType::AT_wait) {
        const auto& orieType = containsForRect(m_pickRt.toRect(), m_paintNode.node.p3);
        setCursorShape(orieType, m_paintNode.node.p3);
    } else if (m_actType == ActionType::AT_picking_custom_rect) {


        if (m_bFistUse) {
            m_paintNode.node.pickedRect = CaptureHelper::rectFromTowPos(m_paintNode.node.p1, m_paintNode.node.p3);
            m_paintNode.node.trackPos.emplace_back(m_paintNode.node.p3);
        } else {
            m_paintNode.node.p2 = e->pos();
        }

        m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
        m_pickRt = m_paintNode.node.absoluteRect;
        setGrayCoverPixmap();

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {

        if (m_bFistUse) {
            if (!allowableRangeErrorForPoint(m_paintNode.node.p3, m_paintNode.node.pt)) {
                m_actType = ActionType::AT_picking_custom_rect;
            }
        } else {
            startEnumWindowsRect();  // 会自动计算和更正 pickRect
        }
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {
        setGraphicsShapeItem(false);
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {

        setMovePickedRect();
        setGrayCoverPixmap();

    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {

        stretchRect(m_paintNode.node.pickedRect, m_paintNode.node.p3, m_stretchPickedRectOrieType);
        m_pickRt = m_paintNode.node.pickedRect.normalized();
        setGrayCoverPixmap();

    }

    // m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
}

void Capture::updateView(QMouseEvent *e)
{
    QPoint point=e->pos();  //QGraphicsView的坐标
    QPointF scenePos = m_view->mapToScene(point);
    printfDebug(e, scenePos);
    // m_dectRect->setRect(m_paintNode.node.pickedRect);
    // for (const auto& it : m_redo) {
    //     drawShape(it, m_scene);
    // }
    m_view->update();
}

// Move or Stretch;
// Ctrl + towards: 外扩
// Shift + towards: 内缩
// towards: 水平移动
void Capture::adjustPickedRect(QKeyEvent *e)
{
    const int pos = 1;
    int totalPos = pos;
    const int rate = 10;
    const bool& ctrl = e->modifiers() == Qt::ControlModifier;
    const bool& shift = e->modifiers() == Qt::ShiftModifier;
    const bool left(e->key() == Qt::Key_A || e->key() == Qt::Key_Left);
    const bool top(e->key() == Qt::Key_W || e->key() == Qt::Key_Up);
    const bool right(e->key() == Qt::Key_D || e->key() == Qt::Key_Right);
    const bool down(e->key() == Qt::Key_S || e->key() == Qt::Key_Down);

    if (shift | ctrl) totalPos = pos * rate;

    QRect rt = m_pickRt.toRect();
    // if (!rt.isValid()) return;

    if (m_actType == ActionType::AT_wait) {
        if (ctrl | shift) m_actType = ActionType::AT_stretch_picked_rect;
        else m_actType = ActionType::AT_move_picked_rect;
    } else {
        // return;
    }

    bool bUpdate = false;
    if (m_actType == ActionType::AT_stretch_picked_rect) {
        if (ctrl) {
            if (left) rt.setLeft(rt.left() - totalPos);
            if (top) rt.setTop(rt.top() - totalPos);
            if (right) rt.setRight(rt.right() + totalPos);
            if (down) rt.setBottom(rt.bottom() + totalPos);
        } else if (shift) {
            if (left) rt.setLeft(rt.left() + totalPos);
            if (top) rt.setTop(rt.top() + totalPos);
            if (right) rt.setRight(rt.right() - totalPos);
            if (down) rt.setBottom(rt.bottom() - totalPos);
        } else {
            qDebug() << "m_actType == ActionType::AT_stretch_picked_rect, but none Modifier!";
        }

        bUpdate = true;
    } else if (m_actType == ActionType::AT_move_picked_rect) {
        if (left) rt.moveLeft(rt.left() - totalPos);
        if (top) rt.moveTop(rt.top() - totalPos);
        if (right) rt.moveRight(rt.right() + totalPos);
        if (down) rt.moveBottom(rt.bottom() + totalPos);

        bUpdate = true;
    }

    // // 截图区域选中为当前屏幕
    // if (ctrl && e->key() == Qt::Key_E) {
    //     static bool turn = true;

    //     if (turn) {
    //         const auto curRt = cursorScrn(QCursor::pos())->geometry();
    //         rt = QRect(mapFromGlobal(curRt.topLeft()), curRt.size());
    //     } else {
    //         rt = QRect(QPoint(0, 0), m_vdRect.size());
    //     }

    //     turn = !turn;
    // }

    const bool& showColorLens = m_actType == ActionType::AT_picking_detection_windows_rect || m_actType == ActionType::AT_picking_custom_rect;
    if (showColorLens) {
        QPoint currentPos = QCursor::pos();
        const int moveAmount = 1; // 设置移动像素数
        if (left) QCursor::setPos(currentPos.x() - moveAmount, currentPos.y());
        if (top) QCursor::setPos(currentPos.x(), currentPos.y() - moveAmount);
        if (right) QCursor::setPos(currentPos.x() + moveAmount, currentPos.y());
        if (down) QCursor::setPos(currentPos.x(), currentPos.y() + moveAmount);

        if (e->key() == Qt::Key_C) {
            qGuiApp->clipboard()->setText(m_colorLens->colorString());
            close();
        } else if (e->key() == Qt::Key_Shift) {
            m_colorLens->setBHex(!m_colorLens->bHex());
        }
        bUpdate = true;
    }

    if (bUpdate) {
        // setGrayCoverPixmap();
        showCustomWidget(m_bar);
        // showPickedRectTips();
        // update();

        if (showColorLens) return;
    }

    if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) return;
    m_actType = ActionType::AT_wait;
}

QString Capture::imageSavePath(const ImageSaveType &types)
{
    QString path = "";

    if (types == ImageSaveType::IST_manual_save) {

        const QString& name = CJ_GET_QSTR("output.manual_save.file_name");
        QFileInfo info (name);
        const bool& lastSuffix = CJ_GET("output.manual_save.remeber_last_image_extension").get<bool>();
        QString suffix = lastSuffix ? CJ_GET_QSTR("output.last_image_extension") : info.suffix();

        const QString& imageName = formatToFileName(info.completeBaseName()) + "." + suffix;

        QString lastDir = CJ_GET_QSTR("output.last_dir");

        const QString& fileter(tr("Image Files(*.png);;Image Files(*.jpg);;Image Files(*.jpeg);;Image Files(*.bmp);;Image Files(*.gif);;All Files(*.*)"));
        path = QFileDialog::getSaveFileName(this, tr("Save Files"), lastDir + "/" + imageName, fileter);

    } else if (types == ImageSaveType::IST_quick_save) {

        const QString& name = CJ_GET_QSTR("output.quick_save.path");
        path = formatToFileName(name);

    } if (types == ImageSaveType::IST_auto_save) {

        const QString& name = CJ_GET_QSTR("output.auto_save.path");
        path = formatToFileName(name);

    } else {
        qDebug() <<"error: types & ImageSaveType:: other !";
    }

    return path;
}

bool Capture::imageSave(const QString &path, const bool &bClose)
{
    hideBorderItem();
    const auto& rt = m_pickRt.toRect();
    if (!rt.isValid()) return false;
    QPixmap pix =  m_mainScrn->grabWindow(this->winId(), rt.x(), rt.y(), rt.width(), rt.height());
    if (pix.isNull()) return false;

    QTime startTime = QTime::currentTime();
    const bool ret = pix.save(path, nullptr, CJ_GET("output.image_quality").get<int>());
    QTime stopTime = QTime::currentTime();
    int elapsed = startTime.msecsTo(stopTime);
    qInfo() << "btnSave() pixmap save time: " << elapsed << "ms" << pix.size() << "image path:" << path;

    // if (CJ_GET("interface.auto_copy_to_clipbaoard").get<bool>()) {
    //     QClipboard* clipboard = QApplication::clipboard();
    //     clipboard->setPixmap(pix);  // 由于 Qt 库会在应用程序终止时释放剪贴板对象; 故此处内存增加是必然的，不用额外 delete 处理； 氪！排查这么久结论居然是这个
    // }

    if (CJ_GET("output.auto_save.enable").get<bool>()) {
        const auto& auto_save_path = imageSavePath(ImageSaveType::IST_auto_save);
        if (!auto_save_path.isEmpty())
            pix.save(auto_save_path, nullptr, CJ_GET("output.image_quality").get<int>());
    }

    // 记住上次的保存的后缀和最后一次的路径
    if (!path.isEmpty()) {
        const QFileInfo fileInfo(path);
        CJ_SET("output.last_dir", fileInfo.absolutePath().toStdString());
        CJ_SET("output.last_image_extension", fileInfo.suffix().toStdString());
        // qDebug() << "======>" << fileInfo.absolutePath() << fileInfo.suffix();
    }

    if (bClose)
        close();

    return ret;
}

QPixmap Capture::finishPixmap()
{
    hideBorderItem();
    QPixmap retPix;
    const auto& rt = m_pickRt.toRect();
    if (!rt.isValid()) return retPix;
    retPix =  m_mainScrn->grabWindow(this->winId(), rt.x(), rt.y(), rt.width(), rt.height());
    return retPix;
}

void Capture::imageQuickSave()
{
    const auto& path = imageSavePath(ImageSaveType::IST_quick_save);
    const bool ok = imageSave(path);
    if (CJ_GET("output.quick_save.show_notification").get<bool>())
        COMM.sigShowSystemMessagebox(ok ? tr("Success") : tr("Failed"), tr("Image save to %1").arg(path));
}

void Capture::isDarkThemeChangeQss()
{
    if (XLINUX_DISTRO == "deepin_uos") {  // light-#f8f8f8  dark-#252525
        QPalette pal = qApp->palette();
        QColor bgColor = pal.color(QPalette::Window);
//        qDebug() << "bgColor.lightness():" << bgColor.lightness();

        if (bgColor.lightness() < 128)  // lightness 值小于 128 表示暗色
            setStyleSheet("background-color: #f8f8f8");

    } else if (XLINUX_DISTRO == "debian") {
        QProcess process;
        process.start("gsettings", QStringList() << "get" << "org.gnome.desktop.interface" << "color-scheme");
        process.waitForFinished();
        QString output = process.readAllStandardOutput().trimmed();

        if (output == "'prefer-dark'")  // 如果输出为 "prefer-dark"，表示启用暗色主题
            setStyleSheet("background-color: #f8f8f8");

    } else {
        setStyleSheet("background-color: #f8f8f8");
    }
}


void Capture::resizeEvent(QResizeEvent *e)
{
    QSize newSize = e->size();  // 获取当前窗口的大小
    m_scene->setSceneRect(0, 0, newSize.width(), newSize.height());  // 调整 QGraphicsScene 的大小以匹配新的视图大小
    m_view->setSceneRect(m_scene->sceneRect());
    m_scene->update();
    m_view->update();
    QWidget::resizeEvent(e);    // 调用基类的 resizeEvent，以确保正常的窗口大小调整
}

void Capture::keyReleaseEvent(QKeyEvent *e)
{
    if (m_bFistUse) return;
    // qInfo() << "------Capture::keyReleaseEvent()" << e->key() << "!m_bFistUse:" << !m_bFistUse;
    if (e->key() == Qt::Key_Escape) {
        close();
    } else if (e->key() == Qt::Key_Tab) { // 阻止 Tab 键的默认焦点切换行为
        const bool& bMinLevelDepth = CJ_GET("general.auto_detection_windows_rect_top_level");
        CJ_SET("general.auto_detection_windows_rect_top_level", !bMinLevelDepth);
        firstRectNodesAssignmentNode();
        m_pickRt = toAbsoluteRect(m_paintNode.node.pickedRect);
        setGrayCoverPixmap();
        e->ignore();
        return;
    }

    adjustPickedRect(e);
    QWidget::keyReleaseEvent(e);
}

void Capture::initUI()
{
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowsSize();
    //-------------------------------------------------
    // Create a layout and add the view to it
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_view);
    layout->setContentsMargins(0, 0, 0, 0); // Optional: Remove margins
    layout->setSpacing(0); // Optional: Remove spacing
    setLayout(layout);

    // Ensure the view resizes with the widget
    m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_view->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);      // Fix: 绘画多个手绘三个圆轨迹，后面会覆盖前面的
    // Set up the scene and view
    m_view->setScene(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setRenderHint(QPainter::SmoothPixmapTransform);
    // m_view->setCursor(Qt::CrossCursor);                          //设置鼠标光标
    m_view->setMouseTracking(true);                              //设置鼠标跟踪
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);   // 关闭水平和垂直滚动条
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // m_view->setDragMode(QGraphicsView::RubberBandDrag);             //设置拖动模式, 可以框选图形
    // m_view->setRubberBandSelectionMode(Qt::ContainsItemShape);

    // Optionally set up initial scene size or background
    m_scene->setSceneRect(0, 0, width(), height()); // Example size
    m_view->setSceneRect(m_scene->sceneRect());

    // 初始化背景底色
    if (m_origPix.isNull()) {
        m_origPix =  m_mainScrn->grabWindow(qApp->desktop()->winId(), m_vdRect.x(), m_vdRect.y(), m_vdRect.width(), m_vdRect.height());
        qDebug() << "setOriginalPixmap()， &m_origPix:" << &m_origPix << "m_origPix:" << m_origPix;

        QGraphicsPixmapItem* item = new QGraphicsPixmapItem(m_origPix);
        item->setZValue(-1);           // 确保背景项在最底层
        m_scene->addItem(item);
    }

    // Create ResizableGraphicsItem
    // QGraphicsRectItem* rectItem = new QGraphicsRectItem();
    // rectItem->setRect(0, 0, 100, 100);
    // rectItem->setBrush(Qt::blue);
    // m_scene->addItem(rectItem);

    // Add AxesItem to the scene
    // AxesItem* axesItem = new AxesItem();
    // m_scene->addItem(axesItem);

    // ------------------------------------------------------
    if (m_bar->parent()) m_bar->setAutoFillBackground(true);  // 确保使用背景色填充
    m_bar->move(300, 300);
    m_bar->raise();
    m_bar->hide();

    m_colorLens->raise();
    m_colorLens->show();

    /*! 操蛋，如果 view 添加 QGraphicsProxyWidget* proxy = m_scene->addWidget(logDlg);
     *  那么就会默认实际上有鼠标中跟踪的效果，但是打印又显示 view 鼠标跟踪是 false，就是这么奇怪；
     *
     *  注释下面代码就好了，且 添加如下面代码，则不影响 view 鼠标跟踪的开关效果：
     *  AxesItem* axesItem = new AxesItem(); m_scene->addItem(axesItem);
     *  QGraphicsRectItem* rectItem = new QGraphicsRectItem(); m_scene->addItem(rectItem);*/
    // QGraphicsProxyWidget* proxy = m_scene->addWidget(logDlg);
    // proxy->setZValue(10);  // Ensure it's above other items
    QWidget* logDlg = new QWidget(this);  // 根因在 keyReleaseEvent() override 中处理 tab 焦点转移;和此处this父对象无关
    ui_logDlg->setupUi(logDlg);
    // logDlg->setFocusPolicy(Qt::NoFocus);
    // logDlg->setWindowOpacity(0.8);
    logDlg->setAttribute(Qt::WA_TranslucentBackground, true);                    // 设置窗口为半透明，背景为透明色
    logDlg->setAttribute(Qt::WA_TransparentForMouseEvents, true);                // 设置窗口样式，使其可以穿透所有事件
    logDlg->setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);  // 设置窗口样式为无边框和顶层窗口
    logDlg->setStyleSheet("background-color: rgba(255, 255, 255, 128);");        // 设置背景颜色

    logDlg->resize(1400, 600);
    logDlg->move(100, 1400);
    logDlg->raise();

    logDlg->hide();
#ifdef QT_DEBUG
    logDlg->show();
#endif
}

void Capture::initConnect()
{
    new QShortcut(QKeySequence(Qt::CTRL + Qt::SHIFT + Qt::Key_S),  this, [this](){
        qDebug() << "Press CTRL + SHIFT + S";
        imageQuickSave();
    });

    connect(m_view, &ZGraphicsView::sigMousePress, this, &Capture::onMousePressEvent);
    connect(m_view, &ZGraphicsView::sigMouseRelease, this, &Capture::onMouseReleaseEvent);
    connect(m_view, &ZGraphicsView::sigMouseMove, this, &Capture::onMouseMoveEvent);
    connect(m_view, &ZGraphicsView::sigMouseDoubleClickEvent, this, &Capture::onMouseDoubleClickEvent);
    connect(m_view, &ZGraphicsView::sigKeyRelease, this, &Capture::onKeyReleaseEvent);
    connect(m_view, &ZGraphicsView::sigWheel, this, &Capture::onWheelEvent);
    connect(m_view, &ZGraphicsView::sigClose, this, &Capture::onCloseEvent);

    connect(m_bar, &ToolBar::sigTopBar, this, &Capture::onTopBar);
    connect(m_bar, &ToolBar::sigBottomBar, this, &Capture::onBottomBar);
    connect(m_bar, &ToolBar::sigBottomBarOther, this, &Capture::onBottomBarOther);

    connect(this, &Capture::sigAutoDisableUndoAndRedo, m_bar, &ToolBar::onAutoDisableUndoAndRedo);
    connect(this, &Capture::sigBottomBarUIChanged, m_bar, &ToolBar::onBottomBarUIChanged);
    connect(this, &Capture::sigFontPtChanged, m_bar, &ToolBar::onFontPtChanged);

    connect(&COMM, &Communication::sigImgTransFinshed, this, &Capture::onImgTransFinshed);
}

void Capture::setWindowsSize()
{
#if 0
    resize(1200, 900);
#else

    #if defined(Q_OS_WIN) ||  defined(Q_OS_LINUX)

    #ifdef QT_DEBUG
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint);  // | Qt::WindowStaysOnTopHint
    #else
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    #endif

    #ifdef QT_DEBUG
        setWindowFlag(Qt::WindowStaysOnTopHint, false);
        if (m_screens.size() == 1) {
            m_vdRect.setWidth(m_vdRect.width() / 2);
        } else {
            for (const auto& it: m_screens) {
                if (currentScreen() == it) {
                    m_vdRect = it->geometry();
                    break;
                }
            }
        }
    #endif

        setFixedSize(m_vdRect.size());  // fix: 在 Ubuntu 22.04 顶部状态栏和任务栏，全屏位置错误
        move(m_vdRect.topLeft());
    #else // Q_OS_MAC
        m_vdRect = currentScreen()->geometry();
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    #ifdef HALF_SCRN_DEVELOP
    //    setWindowFlag(Qt::WindowStaysOnTopHint, false);
    //    if (m_screens.size() == 1)
    //        m_vdRect.setWidth(m_vdRect.width() / 2);
    #endif

        setFixedSize(m_vdRect.size());   // resize() cannot get the desired effect
        move(m_vdRect.topLeft());
        qDebug() << "#2-->" << m_vdRect << "   " << this->rect();
    #endif

#endif

}

// 使用路径创建一个灰色的 QGraphicsPathItem
void Capture::setGrayCoverPixmap() // 设计为: 在仅在初始化时候被调用一次
{
    static QRectF staRt(-1, -1, 0, 0);
    if (staRt == m_pickRt || !m_pickRt.isValid()) return;
    staRt = m_pickRt;

    if (m_garyItem) {
        QPainterPath emptyPath;
        m_garyItem->setPath(emptyPath); // 设置为空路径以移除所有绘制的内容
    } else {
        m_garyItem  = new QGraphicsPathItem();
        m_scene->addItem(m_garyItem);
        m_garyItem->setZValue(100000);                                     // 确保遮盖层位于背景图项上方: 标准 z = m_bakgPixItem->zValue() + 1; 这里 -1 代替，因为是 -2 开始
        m_garyItem->setFlag(QGraphicsItem::ItemIsSelectable, false);   // 禁用选择功能（可选）
        m_garyItem->setBrush(QBrush(QColor(128, 128, 128, 128)));
        m_garyItem->setPen(Qt::NoPen);
    }

    QPainterPath grayPath;
    grayPath.addRect(rect());
    if (m_pickRt.isValid()) {
        QPainterPath holePath;
        holePath.addRect(m_pickRt);
        grayPath = grayPath.subtracted(holePath);
    }
    m_garyItem->setPath(grayPath);

    setDrawSunnyBorder();
}

void Capture::setImgTransPixmap()
{
    static QRectF staRt(-1, -1, 0, 0);
    if (staRt == m_pickRt || !m_pickRt.isValid()) return;
    staRt = m_pickRt;

    if (m_imgTransItem) {
        m_imgTransItem->setPixmap(QPixmap("")); // 设置为空路径以移除所有绘制的内容
    } else {
        m_imgTransItem->setPixmap(QPixmap());
    }

}

void Capture::setDrawSunnyBorder()
{
    if (m_pickRt.isEmpty()) return;
    if (!m_borderItem) {
        m_borderItem  = new QGraphicsPathItem();
        m_borderItem->setZValue(m_garyItem->zValue() + 1);               // 确保遮盖层位于背景图项上方: 标准 z = m_bakgPixItem->zValue() + 1; 这里 -1 代替，因为是 -2 开始
        m_borderItem->setFlag(QGraphicsItem::ItemIsSelectable, false);   // 禁用选择功能（可选）
        m_borderItem->setBrush(Qt::NoBrush);
        m_scene->addItem(m_borderItem);
    }
    const QColor& color = QColor(CJ_GET_QSTR("interface.border_and_crosshair.border.color"));
    const int& width = CJ_GET("interface.border_and_crosshair.border.width").get<int>();
    m_borderItem->setPen(QPen(color, width));

    QPainterPath path;
    path.addRect(m_pickRt);
    m_borderItem->setPath(path);
}

void Capture::setDrawCrosshair()
{
    const auto& pt = mapFromGlobal(QCursor::pos());
    if (!m_crosshairItem) {
        m_crosshairItem  = new QGraphicsPathItem();
        m_crosshairItem->setZValue(m_borderItem->zValue() + 1);               // 确保遮盖层位于背景图项上方: 标准 z = m_bakgPixItem->zValue() + 1; 这里 -1 代替，因为是 -2 开始
        m_crosshairItem->setFlag(QGraphicsItem::ItemIsSelectable, false);   // 禁用选择功能（可选）
        m_crosshairItem->setBrush(Qt::NoBrush);
        m_scene->addItem(m_crosshairItem);
    }
    const bool& needShow = (m_actType == ActionType::AT_wait && !m_bFistUse) || m_actType == ActionType::AT_picking_detection_windows_rect || m_actType == ActionType::AT_picking_custom_rect;
    const bool& visable = CJ_GET("interface.border_and_crosshair.crosshair.show").get<bool>();
    m_crosshairItem->setVisible(needShow && visable);

    const QColor& color = QColor(CJ_GET_QSTR("interface.border_and_crosshair.crosshair.color"));
    const int& width = CJ_GET("interface.border_and_crosshair.crosshair.width").get<int>();
    m_crosshairItem->setPen(QPen(color, width));

    QPainterPath path;
    const auto& rt(rect());
    path.moveTo(rt.left(), pt.y());
    path.lineTo(rt.right(), pt.y()); // 水平线
    path.moveTo(pt.x(), rt.top());
    path.lineTo(pt.x(), rt.bottom()); // 垂直线
    m_crosshairItem->setPath(path);
}

void Capture::setAutoDisableUndoAndRedo()
{
    const bool bUndoDisable = m_redo.size() > 0 ? false : true;
    const bool bRedoDisable = m_undo.size() > 0 ? false : true;
    emit sigAutoDisableUndoAndRedo(bUndoDisable, bRedoDisable);
}

void Capture::onScrollCapture()
{
    // hide();

#if defined(Q_OS_WIN)

    // HWND hwnd = static_cast<HWND>(m_rectNodes.at(0).ntHWnd); // 获取窗口句柄
    // if (!IsWindow(hwnd)) {
    //     qDebug() << "Invalid window handle!";
    //     return;
    // }

    // // 不断向下滚动直到滚动到底部
    // while (true) {
    //     if (IsScrolledToBottomWithUIAutomation(hwnd)) {  // 弹出消息框
    //         QMessageBox::information(nullptr, "Scroll Complete", "Reached bottom of the window!");
    //         break;
    //     }

    //     SimulateMouseWheelDown(hwnd);
    //     Sleep(50); // 等待滚动完成
    // }

#elif defined(Q_OS_MAC)
#elif defined(Q_OS_LINUX)
#else
#endif

    // close();
}


void Capture::onImgTrans()
{
    if (m_borderItem) m_borderItem->hide();
    if (m_colorLens) m_colorLens->hide();
    if (m_bar) m_bar->hide();
    m_view->update();
    QApplication::processEvents(); // 处理所有挂起的事件, 会处理所有挂起的事件，包括 hide() 和 update() 的效果

    const auto& rt = m_pickRt.toRect();
    if (!rt.isValid()) return;
    QPixmap pix =  m_mainScrn->grabWindow(this->winId(), rt.x(), rt.y(), rt.width(), rt.height());
    const QString& path = getCacheFolder(ImgCacheDir::ICD_out_img_translate) + "/" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".png";
    bool ok = pix.save(path);
    if (!ok) return;

    // 发送对应图片翻译的请求
    NetTencent::TYPE type = NetTencent::TYPE::T_baidu_cloud_ocr;
    QString engine = CJ_GET_QSTR("recognition.image_translate.use_engine");
    if (engine == "tencent_cloud") type = NetTencent::TYPE::T_tencent_cloud_pix_trans;
    else if (engine == "baidu_cloud") type = NetTencent::TYPE::T_baidu_cloud_pix_trans;
    else if (engine == "youdao_cloud") type = NetTencent::TYPE::T_youdao_cloud_pix_trans;
    if (engine.isEmpty()) return;

    m_netTencent.requestAPI(path, type, NetTencent::RECOGNITION::R_img_trans);
}


void Capture::onExtractText()
{    
    const auto& rt = m_pickRt.toRect();
    if (!rt.isValid()) return;

    COMM.onExtractText();
    hideBorderItem();
    QPixmap pix =  m_mainScrn->grabWindow(this->winId(), rt.x(), rt.y(), rt.width(), rt.height());
    QTimer::singleShot(10, [pix](){ COMM.extractTextLoadImage(pix); });  // Fix: 避免直接加载窗口卡住变白色
    close();
}

void Capture::onUndo()
{
    if (m_redo.empty()) return;

    if (m_redo.back().pst == PaintShapeType::PST_serial) {
        if (m_paintNode.id == 0) m_paintNode.serialNode.number -= 1;
        else if (m_paintNode.id == 1) m_paintNode.serialNode.letter = m_paintNode.serialNode.letter.unicode() - 1;
    }

    m_scene->removeItem(m_redo.back().item);
    m_undo.emplace_back(std::move(m_redo.back())); // 在 m_undo 中构造新元素并移动
    m_redo.pop_back(); // 从 m_redo 中移除最后一个元素

    setAutoDisableUndoAndRedo();
    m_view->update();
}

void Capture::onRedo()
{
    if (m_undo.empty()) return;

    m_scene->addItem(m_undo.back().item);
    m_redo.emplace_back(std::move(m_undo.back())); // 移动最后一个元素到 m_redo
    m_undo.pop_back(); // 从 m_undo 中移除最后一个元素

    setAutoDisableUndoAndRedo();
    m_view->update();
}

void Capture::onCancel()
{
    close();
}

void Capture::onPin()
{
#ifdef Q_OS_MAC
    setWindowFlags(Qt::Dialog);
    showNormal();
#endif

    const QRect& rect = m_pickRt.toRect();
    PinWidget* w = new PinWidget(finishPixmap(), nullptr);
    const int opacity = CJ_GET("pin.opacity").get<int>();
    const int max = CJ_GET("pin.maximum_size").get<int>();
    const int& margin = w->layoutMargin();
    w->setWindowOpacity(opacity / 100.0);
    w->setMaximumSize(QSize(max, max));
    w->resize(rect.size());
    w->move(mapToGlobal(rect.topLeft()) - QPoint(margin, margin)); // fix: 边框偏移给归位
    w->show();

    close();
}

void Capture::onSave()
{
    const auto& path = imageSavePath(ImageSaveType::IST_manual_save);
    imageSave(path, true);
}

void Capture::hideBorderItem()
{
    if (m_garyItem) m_garyItem->hide();
    if (m_borderItem) m_borderItem->hide();
    if (m_colorLens) m_colorLens->hide();
    if (m_bar) m_bar->hide(); // fix:#54

    m_view->update();
    QApplication::processEvents(); // 处理所有挂起的事件, 会处理所有挂起的事件，包括 hide() 和 update() 的效果
}

void Capture::onCopy()
{
    hideBorderItem();
    const auto& rt = m_pickRt.toRect();

    if (rt.isValid()) {
        QPixmap pix =  m_mainScrn->grabWindow(this->winId(), rt.x(), rt.y(), rt.width(), rt.height());

        if (!pix.isNull()) {
            QClipboard* clipboard = QApplication::clipboard();   // 将新的QPixmap复制到剪贴板
            clipboard->setPixmap(pix);                           // 由于 Qt 库会在应用程序终止时释放剪贴板对象; 故此处内存增加是必然的，不用额外 delete 处理； 氪！排查这么久结论居然是这个
        }
    } else {
        return;
    }

    close();
}

void Capture::setColorLensVisible()
{
    // 同时显示放大镜
    const bool ok = m_actType == ActionType::AT_picking_detection_windows_rect || m_actType == ActionType::AT_picking_custom_rect;
    if (ok) {
        showCustomWidget(m_colorLens);
        m_colorLens->setPixmap(mapFromGlobal(QCursor::pos()), m_origPix);
    } else {
        m_colorLens->hide();
    }
}

void Capture::setItemProperty(QGraphicsItem *item)
{

    // item->setFlags(QGraphicsItem::ItemIsMovable         //可移动
    //                | QGraphicsItem::ItemIsSelectable    //可选中
    //                | QGraphicsItem::ItemIsFocusable);   //可以获得焦点

    // item->setData(ItemId,++seqNum);             //图形项编号
    // item->setData(ItemDesciption,desciptionm_paNode.node.p1);   //图形项描述
    // m_scene->clearSelection();
    // item->setSelected(true);
}

void Capture::autoSerialIncrease()
{
    if (m_paintNode.id == 0) m_paintNode.serialNode.number += 1;
    else if (m_paintNode.id == 1) {
        m_paintNode.serialNode.letter = m_paintNode.serialNode.letter.unicode() + 1;
        if (m_paintNode.serialNode.letter == QChar('Z' + 1)) m_paintNode.serialNode.letter = QChar('a');
    }
}

void Capture::addGraphicsShapeItem()
{
    autoRemovelLastIsText();
    if (m_paintNode.pst == PaintShapeType::PST_rect) {
        m_item = new CustomGraphicsShapeItem(ShapeType::rectangle, nullptr);
    } else if (m_paintNode.pst == PaintShapeType::PST_ellipse) {
        m_item = new CustomGraphicsShapeItem(ShapeType::ellipse, nullptr);
    } else if (m_paintNode.pst == PaintShapeType::PST_arrow) {
        m_item = new CustomGraphicsShapeItem(ShapeType::arrow, nullptr);
    } else if (m_paintNode.pst == PaintShapeType::PST_manual_curve) {
        m_item = new CustomGraphicsShapeItem(ShapeType::manualCurve, nullptr);
    } else if (m_paintNode.pst == PaintShapeType::PST_marker_pen) {
        m_item = new CustomGraphicsShapeItem(ShapeType::markpen, nullptr);
    } else if (m_paintNode.pst == PaintShapeType::PST_fuzzy) {
        m_item = new CustomGraphicsShapeItem(ShapeType::blur, nullptr, this);
    } else if (m_paintNode.pst == PaintShapeType::PST_serial) {

        m_item = new CustomGraphicsShapeItem(ShapeType::serial, nullptr);
        autoSerialIncrease();

        CustomGraphicsShapeItem* item = static_cast<CustomGraphicsShapeItem*>(m_item); // 除了 PST_text 是GraphicsTextItem ，其余都是 CustomGraphicsShapeItem
        item->updatePaintNode(m_paintNode);  // 刷新最后一个绘画图形,重新更改其大小

    } else if (m_paintNode.pst == PaintShapeType::PST_point) {
    } else if (m_paintNode.pst == PaintShapeType::PST_text) {

        bool isInEdit = false;
        GraphicsTextItem* textItem = nullptr;
        int n = 0;
        for (const auto& it : m_redo) {
            if (it.pst == PaintShapeType::PST_text) {

                textItem = static_cast<GraphicsTextItem*>(it.item);
                QRectF rt = textItem->boundingRect();

                qDebug() << "n: " << n ++ << "textItem:" << it.item << textItem->boundingRect() << textItem->mapRectToScene(rt)
                         << m_paintNode.node.p1 << (textItem->mapRectToScene(rt).contains(m_paintNode.node.p1) ? "true" : "false");

                if (textItem->mapRectToScene(rt).contains(m_paintNode.node.p1)) {
                    isInEdit = true;
                    break;
                }
            }
        }

        if (isInEdit) {
            return;
        }

        m_item = new GraphicsTextItem("", nullptr);
        GraphicsTextItem* text = static_cast<GraphicsTextItem*>(m_item);
        if (!text || !m_bar) return;
        const auto& da = m_bar->da();

        autoCurScrnScaleFontPoint(text->pos());
        text->setTextFont(m_paintNode.font);
        text->setTextCharFormat(m_paintNode.textStyles);
        text->setTextColor(m_paintNode.pen.color());
        m_item->setPos(m_paintNode.node.p1);
        m_paintNode.item = m_item;

        m_redo.push_back(m_paintNode);    // Text 特殊，单击时候就入栈
        setAutoDisableUndoAndRedo();

    } else {
        // do nothing
    }

    if (!m_item) return;
    static int z = 0;
    m_item->setZValue(z++);      //叠放顺序号
    m_scene->addItem(m_item);
    m_item->update();
    // qDebug() << "--------1------>" << m_scene->items().size() << m_scene->items().size() -1 << m_paintNode.pen;

}

void Capture::setGraphicsShapeItem(const bool stacked)
{
    // autoRemovelLastIsText();
    if (!m_item) return;
    m_item->setPen(m_paintNode.pen);
    m_item->setBrush(m_paintNode.id == 0 ? Qt::NoBrush : m_paintNode.brush);

    // 下面开始就是 mouse move/release 相关的事件私有处理函数了
    if (m_paintNode.pst == PaintShapeType::PST_manual_curve) {  // 只有这个才需要记录中间的轨迹点
        m_paintNode.node.trackPos.emplace_back(m_paintNode.node.p3);
    }

    if (m_paintNode.pst == PaintShapeType::PST_serial) { // PST_serial release 不能执行下面的 m_paintNode.node.pickedRect = CaptureHelper::rectFromTowPos(m_paintNode.node.p1, m_paintNode.node.p2); 否者某些会被吞掉

    } else {
        m_paintNode.node.pickedRect = CaptureHelper::rectFromTowPos(m_paintNode.node.p1, m_paintNode.node.p2);  // PaintShapeType::PST_serial 执行这一行就会被吞部分序号
        m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
        const auto& orieType = containsForRect(m_paintNode.node.pickedRect, m_paintNode.node.p3);
        setCursorShape(orieType, m_paintNode.node.p3);

    }

    QAbstractGraphicsShapeItem* absItem = static_cast<QAbstractGraphicsShapeItem*>(m_item);
    if (absItem) {

        if (m_paintNode.pst == PaintShapeType::PST_text) {    // 文字编辑
            m_item = nullptr;  // Fix: 编辑文字后，选择矩形，椭圆等，滑动时候其还是指向的生成 Text，但m_paintNode.pst 是 PaintShapeType::PST_rect，强转换导致后面函数调用 bug;
            // GraphicsTextItem* textItem = static_cast<GraphicsTextItem*>(m_item);
            m_view->update();
            return;

        } else { // 除了 Text 之外的图形

            CustomGraphicsShapeItem* item = static_cast<CustomGraphicsShapeItem*>(m_item); // 除了 PST_text 是GraphicsTextItem ，其余都是 CustomGraphicsShapeItem
            if (m_paintNode.pst == PaintShapeType::PST_rect) {
                item->setShapeType(ShapeType::rectangle);
            } else if (m_paintNode.pst == PaintShapeType::PST_ellipse) {
                item->setShapeType(ShapeType::ellipse);
            } else if (m_paintNode.pst == PaintShapeType::PST_arrow) {

                ShapeType type = ShapeType::empty;
                if (m_paintNode.id == 0) type = ShapeType::arrow;
                else if (m_paintNode.id == 1) type = ShapeType::line;
                else if (m_paintNode.id == 2) type = ShapeType::polyline;
                item->setShapeType(type);

            } else if (m_paintNode.pst == PaintShapeType::PST_manual_curve) {
                item->setShapeType(ShapeType::manualCurve);
            } else if (m_paintNode.pst == PaintShapeType::PST_marker_pen) {
                item->setShapeType(ShapeType::markpen);
            } else if (m_paintNode.pst == PaintShapeType::PST_fuzzy) {    // 马赛克的模糊程度

                ShapeType type = ShapeType::empty;
                if (m_paintNode.id == 0) type = ShapeType::blur;
                else if (m_paintNode.id == 1) type = ShapeType::mosaic;
                item->setShapeType(type);
            } else if (m_paintNode.pst == PaintShapeType::PST_serial) {
                // item->setShapeType(ShapeType::serial); // 下面刷新就行
            } else {  // PST_manual_curve,  PST_marker_pen 横线的宽度，透明度的调节？;
                item->setPen(m_paintNode.pen);
                item->setBrush(m_paintNode.id == 0 ? Qt::NoBrush : m_paintNode.brush);
            }

            item->updatePaintNode(m_paintNode);  // 刷新最后一个绘画图形,重新更改其大小

            if (stacked) { // mouse release 比 move 多次一步骤
                const bool& valid = m_paintNode.node.p1 != m_paintNode.node.p2;
                if (valid || m_paintNode.pst == PaintShapeType::PST_serial) {  // 按下-松开点构成的矩形是有效，则入栈
                    m_paintNode.item = m_item;
                    m_redo.push_back(m_paintNode);
                    setAutoDisableUndoAndRedo();
                    m_item= nullptr;
                } else {
                    m_scene->removeItem(m_item);
                    delete m_item;
                    m_item = nullptr;
                }

            }
            // qDebug() << "--------2------>" << m_scene->items().size() << m_scene->items() << m_paintNode.pen;
            m_view->update();
        }

    }


}

void Capture::updateLastShapeItem()
{
    QList<QGraphicsItem*> itemList = m_scene->items(Qt::DescendingOrder); // 按照添加顺序获取
    int itemCount = itemList.size();
    if (itemCount < 2 || m_redo.size() <= 0) return;
    // CustomGraphicsShapeItem *item = static_cast<CustomGraphicsShapeItem*>(itemList.at(1));
    PaintNode& paNode = m_redo.back();

    if (paNode.pst == PaintShapeType::PST_text) {

    } else {

        CustomGraphicsShapeItem *item = static_cast<CustomGraphicsShapeItem*>(paNode.item);
        if (m_paintNode.pst != paNode.pst) return;
        if (item) {

            // 【绘画完成后，点击工具栏或滑动滚轮】 对 外层 if 判断用 paNode（已入栈，避免 pst 发生修改）； 内层判断 id 用 m_paintNode.id(当前实际点击的)
            if (paNode.pst == PaintShapeType::PST_rect) {
                item->setShapeType(ShapeType::rectangle);
            } else if (paNode.pst == PaintShapeType::PST_ellipse) {
                item->setShapeType(ShapeType::ellipse);
            } else if (paNode.pst == PaintShapeType::PST_arrow) {

                ShapeType type = ShapeType::empty;
                if (m_paintNode.id == 0) type = ShapeType::arrow;
                else if (m_paintNode.id == 1) type = ShapeType::line;
                else if (m_paintNode.id == 2) type = ShapeType::polyline;
                item->setShapeType(type);

            } else if (paNode.pst == PaintShapeType::PST_manual_curve) {
                item->setShapeType(ShapeType::manualCurve);
            } if (paNode.pst == PaintShapeType::PST_fuzzy) {    // 马赛克的模糊程度

                ShapeType type = ShapeType::empty;
                if (m_paintNode.id == 0) type = ShapeType::blur;
                else if (m_paintNode.id == 1) type = ShapeType::mosaic;
                item->setShapeType(type);

            } else {  // PST_manual_curve,  PST_marker_pen 横线的宽度，透明度的调节？;
                item->setPen(m_paintNode.pen);
                item->setBrush(m_paintNode.id == 0 ? Qt::NoBrush : m_paintNode.brush);
            }

            paNode.id = m_paintNode.id;
            paNode.pointWidth = m_paintNode.pointWidth;
            paNode.fuzzyMosaic = m_paintNode.fuzzyMosaic;
            paNode.fuzzyBlur = m_paintNode.fuzzyBlur;
            paNode.textStyles = m_paintNode.textStyles;
            paNode.fontPt = m_paintNode.fontPt;
            paNode.font = m_paintNode.font;
            paNode.serialNode = m_paintNode.serialNode;
            paNode.editType = m_paintNode.editType;
            paNode.pen = m_paintNode.pen;
            paNode.brush = m_paintNode.brush;

            item->updatePaintNode(paNode);  // 刷新最后一个绘画图形
            m_redo.back().id = m_paintNode.id;
            //
        }

        // item->update();
    }

}

GraphicsTextItem *Capture::lastTextItem()
{
    if (m_redo.size() > 0 && m_redo.back().pst == PaintShapeType::PST_text) {
        GraphicsTextItem* textItem = static_cast<GraphicsTextItem*>(m_redo.back().item); // 判断最后一个是否是 text 且没有填写任何内容？
        if (textItem && !textItem->textDocument()->isEmpty())
            return textItem;
    }

    return nullptr;
}

void Capture::autoRemovelLastIsText()
{
    if (m_redo.size() > 0 && m_redo.back().pst == PaintShapeType::PST_text) {
        GraphicsTextItem* textItem = static_cast<GraphicsTextItem*>(m_redo.back().item); // 判断最后一个是否是 text 且没有填写任何内容？
        if (textItem && textItem->textDocument()->isEmpty()) {

            if (!m_redo.empty()) m_redo.pop_back(); // 丢弃最后一个元素
            m_scene->removeItem(textItem);
            textItem->deleteLater();
            textItem = nullptr;
            // 理论z序号也要少一个，这里就暂时先忽略吧
        }
    }
}

void Capture::setMovePickedRect()
{
    // m_paintNode.node.pickedRect is (0, 0, 0 * 0)
    const auto& px = m_paintNode.node.p3 - m_paintNode.node.pt;
    m_pickRt.translate(px);
    // qDebug() << "11 m_pickRt:" << m_pickRt << px << m_paintNode.node.p3 << m_paintNode.node.pt;
    m_paintNode.node.pt = m_paintNode.node.p3;
}

void Capture::setCursorShape(const MyOrientationType &type, const QPoint &pt)
{
    // CJ.m_cd.isShowCollimatorCursor = false;
    if (m_actType == ActionType::AT_wait) {
        if (type == MyOrientationType::OT_internal) {
            setCursor(Qt::SizeAllCursor);
        } else if (type == MyOrientationType::OT_left || type == MyOrientationType::OT_right) {
            setCursor(Qt::SizeHorCursor);
        } else if (type == MyOrientationType::OT_top || type == MyOrientationType::OT_bottom) {
            setCursor(Qt::SizeVerCursor);
        } else if (type == MyOrientationType::OT_topLeft || type == MyOrientationType::OT_bottomRight) {
            setCursor(Qt::SizeFDiagCursor);
        } else if (type == MyOrientationType::OT_topRight || type == MyOrientationType::OT_bottomLeft) {
            setCursor(Qt::SizeBDiagCursor);
        } else {
            // qDebug() << "---->" << int(m_actType);
            setCursor(Qt::WhatsThisCursor); // 一般都不会触发
        }
    } else if (m_actType == ActionType::AT_drawing_shap_without_text) {
        setCursor(Qt::PointingHandCursor);  // 隐藏光标  // Qt::ArrowCursor  BlankCursor
        // CJ.m_cd.isShowCollimatorCursor = true;
    } else if (m_actType == ActionType::AT_drawing_only_text) {
        setCursor(Qt::IBeamCursor);
        // CJ.m_cd.isShowCollimatorCursor = false;
    }
}


void Capture::showCustomWidget(QWidget *w)
{
    if (!w) return;
    w->raise(); // fix: 本窗口无 Qt::WindowStaysOnTopHint 属性， paintBtnsBar 出现后，在此点击便会消失不见的 bug；
    QPoint pt;

    const bool& isShow = m_actType != ActionType::AT_picking_custom_rect && m_actType != ActionType::AT_picking_detection_windows_rect;
    if (w == m_bar) {
        // 仅如下状态，才需要依赖 m_paintNode.node.absoluteRect 更新 bar 的位置
        const bool needChangePos = m_actType == ActionType::AT_wait
                                   || m_actType == ActionType::AT_picking_detection_windows_rect
                                   || m_actType == ActionType::AT_picking_custom_rect
                                   || m_actType == ActionType::AT_move_picked_rect
                                   || m_actType == ActionType::AT_stretch_picked_rect;

        // qDebug() << "m_actType:" << actionTypeToString(m_actType) << "pt" << pt << "m_paintNode.node.absoluteRect:" << m_paintNode.node.absoluteRect << "needChangePos" << needChangePos; // << "pickedRect:" << pickedRect << "wRect:" << wRect;
        if (m_pickRt.isEmpty() || !needChangePos)
            return; // 此时选中框不能为空

        pt = customWidgetShowPositionRule(CustomWidgetType::CWT_tools_bar);
        w->move(pt);
        isShow ? w->show() : w->hide();
    } else if (w == m_colorLens) {
        pt = customWidgetShowPositionRule(CustomWidgetType::CWT_color_lens);
        w->move(pt);
    }
}

QPoint Capture::customWidgetShowPositionRule(const CustomWidgetType &cwt)
{
    // 根据 input pt 坐标，获取其所在的屏幕的矩形，作为判定条件,返回相对于 Sunny 窗口的相对 rect 坐标
    auto currScrnRect = [this](const QPoint& pt, const bool bGlobal = false) -> const QRect {
        const QScreen* screen = QGuiApplication::screenAt(pt);
        if (!screen) qDebug() << "customWidgetShowPositionRule is failed! screen is nullptr";
        const QRect rect = screen ? screen->geometry() : QRect();
        QRect rt(mapFromGlobal(rect.topLeft()), rect.size());
        return bGlobal ? rect : rt;
    };

    QPoint pt;
    const int space = 10; // 和 pickedRect 之间的间隔
    const QSize& size = m_bar->size();
    static bool prevBTranspose = false;
    if (cwt == CustomWidgetType::CWT_tools_bar) { // 绝对路径 转成相对路径出来

        bool bTranspose = false;  // 适当时需要翻转对调两个 bar 的位置

        const auto& rt = m_pickRt.toRect();
        const  QRect& absRt = rt.isValid() ? rt : m_paintNode.node.absoluteRect;
        const int barWidth = size.width(); // Horizontal 模式使用这个体验更佳
        if(absRt.bottom() + m_bar->height() + space <= currScrnRect(mapToGlobal(absRt.bottomRight())).bottom()) {  // 右底部外侧
            pt = absRt.bottomRight() + QPoint(-1 * barWidth, space);
        } else if (absRt.top() - m_bar->height() - space > currScrnRect(mapToGlobal(absRt.topRight())).top()) {   // 右顶部外侧
            pt = absRt.topRight() - QPoint(barWidth, space + size.height());
            bTranspose = true;
        } else {  // 右顶部内侧
            pt = absRt.topRight() + QPoint(-barWidth - space, space);
        }

        // fix: 矩形框多窄，且在屏幕左边缘位置
        if (mapToGlobal(pt).x() <= m_vdRect.left()) pt.setX(mapFromGlobal(m_vdRect.topLeft()).x());
        else if (mapToGlobal(pt).x() + barWidth >= m_vdRect.right()) pt.setX(mapFromGlobal(m_vdRect.topRight()).x() - barWidth);

        if (prevBTranspose != bTranspose) {
            m_bar->transposePaintBar(bTranspose);
            prevBTranspose = bTranspose;
        }

    } else if (cwt == CustomWidgetType::CWT_color_lens) {

            const int margin = space * 3.5;
            const auto& pos = QCursor::pos();
            pt = pos + QPoint(margin, margin);
            const auto& mgSize = m_colorLens->rect().size();

            // 超过当前的底部 & 超过当前的右侧
            if(pos.y() + mgSize.height() + margin >= currScrnRect(pos, true).bottom()) pt.setY(pos.y() - mgSize.height() - space);
            if (pos.x() + mgSize.width() + margin >= currScrnRect(pos, true).right()) pt.setX(pos.x() - mgSize.width() - space);
            pt = mapFromGlobal(pt);
    } else {
        qDebug() << "unknow CustomWidgetType!";
    }

    return pt;
}

void Capture::rectNodesMapFromGlobal()
{
    const double& dpr = qGuiApp->primaryScreen()->devicePixelRatio();
    for (auto& it : m_rectNodes) {
        const auto& rect = xrectToQRect(it.rect);
        const auto& topLeft = mapFromGlobal(rect.topLeft());
        it.relativelyRect.left = topLeft.x() / dpr;
        it.relativelyRect.top = topLeft.y() / dpr;
        it.relativelyRect.right = (topLeft.x() + rect.width()) / dpr;
        it.relativelyRect.bottom = (topLeft.y() + rect.height()) / dpr;
    }
}

void Capture::firstRectNodesAssignmentNode()
{
    if (m_rectNodes.size() == 0) return;

    int level = 0;
    const bool& bTopLevel =  CJ_GET("general.auto_detection_windows_rect_top_level").get<bool>();
#ifdef Q_OS_WIN
    level = bTopLevel ? 0 : m_rectNodes.size() - 1;
#elif defined(Q_OS_LINUX)
    level = bTopLevel ? m_rectNodes.size() - 1 : 0;
#elif defined(Q_OS_MAC)
#endif

    const auto& it = m_rectNodes.at(level);
    const auto& relativelyRect = xrectToQRect(it.relativelyRect);

    m_paintNode.node.p1 = relativelyRect.topLeft();
    m_paintNode.node.p2 = relativelyRect.bottomRight();
    m_paintNode.node.p3 = relativelyRect.bottomRight();
    m_paintNode.node.pickedRect = relativelyRect;
    m_paintNode.node.absoluteRect = toAbsoluteRect(m_paintNode.node.pickedRect);
    m_pickRt = toAbsoluteRect(m_paintNode.node.pickedRect);
}

void Capture::preDestruction()
{
    if (m_item && !m_item->scene()) delete m_item;
    if (m_bar) m_bar->deleteLater();
    if (m_colorLens) m_colorLens->deleteLater();
    if (m_screens.size()) m_screens.clear();
    if (m_rectNodes.size()) m_rectNodes.clear();
    m_mainScrn = nullptr;
    if (!m_origPix.isNull()) m_origPix = QPixmap();
    if (m_borderItem) m_borderItem = nullptr;
    if (m_crosshairItem) m_crosshairItem = nullptr;

    CJ.onSyncToFile();
    // if (!m_mosaicPix.isNull()) m_mosaicPix = QPixmap();
    // if (m_rectNodes.size()) m_rectNodes.clear();
    // if (m_magnifyingGlass) m_magnifyingGlass->deleteLater();
    // if (m_guideTips) m_guideTips->deleteLater();
    // if (m_debugLog) m_debugLog->deleteLater(); // 仅调试用
}




void Capture::printfDebug(QMouseEvent *e, QPointF scenePos)
{
#define BOOL_QSTRING(b) b ? "true" : "false"

    QString t1 = QString("Relative:(%1, %2)    Absolute:(%3, %4)\n")
                     .arg(e->x()).arg(e->y()).arg(scenePos.x()).arg(scenePos.y());

    QString t2 = QString("hasMouseTracking: %1\n"
                         "m_view->hasMouseTracking: %2\n")
                     .arg(BOOL_QSTRING(hasMouseTracking()))
                     .arg(BOOL_QSTRING(m_view->hasMouseTracking()));

    // QString t3 = QString("m_bFistUse: %1    m_bAutoDetectRect: %2\n"
    //                      "m_HotKeyType: %3    m_actType: %4\n")
    //                  .arg(BOOL_QSTRING(m_bFistUse)).arg(BOOL_QSTRING(m_bAutoDetectRect))
    //                  .arg(hotKeyTypeToString(m_HotKeyType)).arg(actionTypeToString(m_actType));
    QString t3 = QString("m_actType: %4\n").arg(actionTypeToString(m_actType));

    QString t4 = QString("---------------m_paintNode.node---------------\n"
                         "p1:(%1, %2)    p2:(%3, %4)    p3:(%5, %6)\n"
                         "pt:(%7, %8)    pickedRect:(%9, %10, %11x%12)    absoluteRect:(%13, %14, %15x%16)\n"
                         "trackPos: %17")
                     .arg(m_paintNode.node.p1.x()).arg(m_paintNode.node.p1.y()).arg(m_paintNode.node.p2.x()).arg(m_paintNode.node.p2.y()).arg(m_paintNode.node.p3.x()).arg(m_paintNode.node.p3.y())
                     .arg(m_paintNode.node.pt.x()).arg(m_paintNode.node.pt.y())
                     .arg(m_paintNode.node.pickedRect.x()).arg(m_paintNode.node.pickedRect.y()).arg(m_paintNode.node.pickedRect.width()).arg(m_paintNode.node.pickedRect.height())
                     .arg(m_paintNode.node.absoluteRect.x()).arg(m_paintNode.node.absoluteRect.y()).arg(m_paintNode.node.absoluteRect.width()).arg(m_paintNode.node.absoluteRect.height())
                     .arg(m_paintNode.node.trackPos.size());

    QString str1;
    QDebug debug(&str1);
    debug << "\n\n---------------m_paintNode---------------\n[node] p1:" << m_paintNode.node.p1 << "p2:" << m_paintNode.node.p2 << "p3:" << m_paintNode.node.p3 << "\n"
          << "pickedRect:" << m_paintNode.node.pickedRect << "absoluteRect:" << m_paintNode.node.absoluteRect << "\n"
          // << "item:" << m_paintNode.item << "\n"
          << "    " << "pst:" << paintShapeTypeToString(m_paintNode.pst) << "id:" << m_paintNode.id << "    " << "pointWidth:" << m_paintNode.pointWidth << "\n"
          << "pen:" << m_paintNode.pen << "    " << "brush:" << m_paintNode.brush << "\n"
          << "id:" <<m_paintNode.id <<"fuzzyMosaic:" << m_paintNode.fuzzyMosaic << "    " << "fuzzyBlur:" << m_paintNode.fuzzyBlur << "\n"
          << "serialNode:" << m_paintNode.serialNode.printfInfo() << "\n"
          << "editType:" << (int)m_paintNode.editType << "m_redo:" << m_redo.size() << "m_undo:" << m_undo.size();

    ui_logDlg->plainTextEdit->setPlainText(t1 + t2 + t3 + t4 + str1);
}

PaintNode Capture::paintNode() const
{
    return m_paintNode;
}

QPixmap Capture::origPixCopy(const QRect &rect)
{
    return m_origPix.copy(rect);
}

const QRect xrectToQRect(const XRECT &rect)
{
    return QRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}
