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
#include <QGraphicsProxyWidget>
#include "item/axesitem.h"

Capture::Capture(QWidget *parent)
    : QWidget(parent)
    , ui_logDlg(new Ui::CaptureLogDlg)
    , m_view(new ZGraphicsView(this))
    , m_scene(new QGraphicsScene(this))
    , m_bakgPixItem(new QGraphicsPixmapItem())
    , m_grayCoverItem(new QGraphicsPathItem())
    , m_bar(new ToolBar(nullptr))
    , m_screens(qGuiApp->screens())
    , m_mainScrn(qGuiApp->primaryScreen())  // 使用 this 为父对象，则用后面可解透明效果 m_bar->setStyleSheet("background-color: white;");
    , m_vdRect(m_mainScrn->virtualGeometry())
    , m_bFistUse(false)
    , m_bAutoDetectRect(false)
    , m_stretchPickedRectOrieType(OrientationType::OT_empty)
    , m_actType(ActionType::AT_wait)
{
    initUI();
    setOriginalPixmap();
    setGrayCoverPixmap(/*QRectF(200, 200, 500, 500)*/);


    if (m_actType == ActionType::AT_wait) {
        if (m_bAutoDetectRect) {
            m_actType = ActionType::AT_picking_detection_windows_rect;
            setMouseTracking(true);
        } else {
            m_actType = ActionType::AT_picking_custom_rect;
            setMouseTracking(true);
        }
    }


    QWidget* logDlg = new QWidget(this);
    ui_logDlg->setupUi(logDlg);
    /*! 操蛋，如果 view 添加 QGraphicsProxyWidget* proxy = m_scene->addWidget(logDlg);
     *  那么就会默认实际上有鼠标中跟踪的效果，但是打印又显示 view 鼠标跟踪是 false，就是这么奇怪；
     *
     *  注释下面代码就好了，且 添加如下面代码，则不影响 view 鼠标跟踪的开关效果：
     *  AxesItem* axesItem = new AxesItem(); m_scene->addItem(axesItem);
     *  QGraphicsRectItem* rectItem = new QGraphicsRectItem(); m_scene->addItem(rectItem);*/
    // QGraphicsProxyWidget* proxy = m_scene->addWidget(logDlg);
    // proxy->setZValue(10);  // Ensure it's above other items
    logDlg->setStyleSheet("background-color: white;");
    logDlg->resize(1400, 1000);
    logDlg->move(100, 1000);
    logDlg->raise();
    logDlg->show();
    //-------------------------------------------------
    m_bar->hide();
    m_bar->raise();
    m_bar->move(300, 300);

    connect(m_view, &ZGraphicsView::sigMousePress, this, &Capture::onMousePress);
    connect(m_view, &ZGraphicsView::sigMouseRelease, this, &Capture::onMouseRelease);
    connect(m_view, &ZGraphicsView::sigMouseMove, this, &Capture::onMouseMove);

    // connect(m_view, &ZGraphicsView::sigMousePress, m_bar, &ToolBar::onMousePress);
    // connect(m_view, &ZGraphicsView::sigMouseRelease, m_bar, &ToolBar::onMouseRelease);
    // connect(m_view, &ZGraphicsView::sigMouseMove, m_bar, &ToolBar::onMouseMove);
    //-------------------------------------------------
}

Capture::~Capture()
{
    // m_view + m_scene: The view and scene are managed by the parent, no need to delete explicitly
    if (m_bar) {
        m_bar->hide();
        m_bar->deleteLater();
    }
}


void Capture::initUI()
{
    // resize(1200, 900);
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

    //-------------------------------------------------
    // Create a layout and add the view to it
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_view);
    layout->setContentsMargins(0, 0, 0, 0); // Optional: Remove margins
    layout->setSpacing(0); // Optional: Remove spacing
    setLayout(layout);

    // Ensure the view resizes with the widget
    // m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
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

    // Create ResizableGraphicsItem
    QGraphicsRectItem* rectItem = new QGraphicsRectItem();
    setItemProperty(rectItem, "矩形");
    rectItem->setRect(0, 0, 100, 100);
    rectItem->setBrush(Qt::blue);
    m_scene->addItem(rectItem);

    // Add AxesItem to the scene
    AxesItem* axesItem = new AxesItem();
    m_scene->addItem(axesItem);

    initConnect();
}

void Capture::initConnect()
{
    connect(m_bar, &ToolBar::sigTopBar, this, &Capture::onTopBar);
    connect(m_bar, &ToolBar::sigBottomBar, this, &Capture::onBottomBar);
}

void Capture::setOriginalPixmap()
{
    if (m_origPix.isNull()) {
        m_origPix =  m_mainScrn->grabWindow(qApp->desktop()->winId(), m_vdRect.x(), m_vdRect.y(), m_vdRect.width(), m_vdRect.height());
        qDebug() << "setOriginalPixmap()， &m_origPix:" << &m_origPix << "m_origPix:" << m_origPix;

        m_bakgPixItem->setPixmap(m_origPix);
        m_bakgPixItem->setZValue(-2);           // 确保背景项在最底层
        m_scene->addItem(m_bakgPixItem);
    } else {
        m_scene->removeItem(m_bakgPixItem);   // 应该是用不上的
    }
}

// 使用路径创建一个灰色的 QGraphicsPathItem
void Capture::setGrayCoverPixmap(const QRectF rt)
{
    static QRectF staRt(-1, -1, 0, 0);
    if (staRt == rt) return;
    staRt = rt;

    if (m_grayCoverItem) {
        m_scene->removeItem(m_grayCoverItem);
        QPainterPath emptyPath;
        m_grayCoverItem->setPath(emptyPath); // 设置为空路径以移除所有绘制的内容
    }

    QPainterPath grayPath;
    grayPath.addRect(m_vdRect);

    if (rt.isValid()) {
        QPainterPath holePath;
        holePath.addRect(rt);
        grayPath = grayPath.subtracted(holePath);
    }

    m_grayCoverItem->setPath(grayPath);
    m_grayCoverItem->setBrush(QBrush(QColor(128, 128, 128, 128))); // 灰色，50% 透明
    m_grayCoverItem->setPen(Qt::NoPen); // 无边框

    m_scene->addItem(m_grayCoverItem);
    m_grayCoverItem->setZValue(m_bakgPixItem->zValue() + 1);            // 确保遮盖层位于背景图项上方
    m_grayCoverItem->setFlag(QGraphicsItem::ItemIsSelectable, false);   // 禁用选择功能（可选）

}

QScreen *Capture::currentScreen(const QPoint &pos) const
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

    QString t4 = QString("---------------m_node---------------\n"
                         "p1:(%1, %2)    p2:(%3, %4)    p3:(%5, %6)\n"
                         "pt:(%7, %8)    pickedRect:(%9, %10, %11x%12)    absoluteRect:(%13, %14, %15x%16)\n"
                         "trackPos: %17")
                     .arg(m_node.p1.x()).arg(m_node.p1.y()).arg(m_node.p2.x()).arg(m_node.p2.y()).arg(m_node.p3.x()).arg(m_node.p3.y())
                     .arg(m_node.pt.x()).arg(m_node.pt.y())
                     .arg(m_node.pickedRect.x()).arg(m_node.pickedRect.y()).arg(m_node.pickedRect.width()).arg(m_node.pickedRect.height())
                     .arg(m_node.absoluteRect.x()).arg(m_node.absoluteRect.y()).arg(m_node.absoluteRect.width()).arg(m_node.absoluteRect.height())
                     .arg(m_node.trackPos.size());

    QString str1;
    QDebug debug(&str1);
    debug << "\n\n---------------m_paintNode---------------\n[node] p1:" << m_paintNode.node.p1 << "p2:" << m_paintNode.node.p2 << "p3:" << m_paintNode.node.p3 << "\n"
          << "pickedRect:" << m_paintNode.node.pickedRect << "absoluteRect:" << m_paintNode.node.absoluteRect << "\n"
          << "item:" << m_paintNode.item << "\n"
          << "visible:" << m_paintNode.visible << "    " << "pst:" << paintShapeTypeToString(m_paintNode.pst) << "id:" << m_paintNode.id << "    " << "pointWidth:" << m_paintNode.pointWidth << "\n"
          << "pen:" << m_paintNode.pen << "    " << "brush:" << m_paintNode.brush << "\n"
          << "fuzzyMosaic:" << m_paintNode.fuzzyMosaic << "    " << "fuzzyBlur:" << m_paintNode.fuzzyBlur << "\n"
          << "serialNode:" << m_paintNode.serialNode.printfInfo() << "\n"
          << "editType:" << (int)m_paintNode.editType << "m_redo:" << m_redo.size() << "m_undo:" << m_undo.size();

    ui_logDlg->plainTextEdit->setPlainText(t1 + t2 + t3 + t4 + str1);
}

void Capture::setItemProperty(QGraphicsItem *item, QString desciption)
{
    item->setFlags(QGraphicsItem::ItemIsMovable         //可移动
                   | QGraphicsItem::ItemIsSelectable    //可选中
                   | QGraphicsItem::ItemIsFocusable);   //可以获得焦点
    // item->setZValue(++frontZ);      //叠放顺序号

    // item->setData(ItemId,++seqNum);             //图形项编号
    // item->setData(ItemDesciption,desciption);   //图形项描述

    // m_scene->addItem(item);       //添加到场景
    m_scene->clearSelection();
    // item->setSelected(true);
}

void Capture::showCustomWidget(QWidget *w)
{
    if (!w && m_node.pickedRect.isEmpty()) return;
    w->raise(); // fix: 本窗口无 Qt::WindowStaysOnTopHint 属性， paintBtnsBar 出现后，在此点击便会消失不见的 bug；

    const QRect& pickedRect(m_node.absoluteRect);
    QPoint pt;

    const bool& isShow = m_actType != ActionType::AT_picking_custom_rect && m_actType != ActionType::AT_picking_detection_windows_rect;
    if (w == m_bar) {

        pt = customWidgetShowPositionRule(CustomWidgetType::CWT_tools_bar);
        w->move(pt);
        //        qDebug() << "m_actType:" << actionTypeToString(m_actType) << "pt" << pt << "pickedRect:" << pickedRect << "wRect:" << wRect;
        isShow ? w->show() : w->hide();
    }
    // else if (w == m_pickedRectTips) {

    //     pt = customWidgetShowPositionRule(CustomWidgetType::CWT_picked_rect_tooptip);
    //     w->move(pt);
    //     pickedRect.isValid() && isShow ? w->show() : w->hide();
    // } else if (w == m_magnifyingGlass) {

    //     pt = customWidgetShowPositionRule(CustomWidgetType::CWT_magnifyingGlass);
    //     w->move(pt);
    //     // pickedRect.isValid() && isShow ? w->show() : w->hide();
    // }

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
    const  QRect& absRt = m_node.absoluteRect;
    if (cwt == CustomWidgetType::CWT_tools_bar) {

        bool bTranspose = false;  // 适当时需要翻转对调两个 bar 的位置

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

    }
    // else if (cwt == CustomWidgetType::CWT_picked_rect_tooptip) {

    //     if(absRt.top() - m_pickedRectTips->height() - space >= currScrnRect(mapToGlobal(absRt.topLeft())).top()) {                    // 左顶部外侧
    //         pt = absRt.topLeft() - QPoint(0, m_pickedRectTips->height() + space);

    //         const QRect rt(pt, m_pickedRectTips->size());
    //         if (rt.intersects(QRect(m_bars->mapToParent(m_bars->rect().topLeft()), m_bars->rect().size()))) {  // 两者相交
    //             const int& tipsY = absRt.top() - m_pickedRectTips->height() - space * 2 - m_bars->height();
    //             if (tipsY >= currScrnRect(mapToGlobal(absRt.topLeft())).top()) pt.setY(tipsY);   // tips 在 boolbar 上面； 原则是尽量在外面，非里面
    //             else pt.setY(absRt.top() + space);                                               // tips 在选中框的顶部的内侧
    //         }

    //     } else if (absRt.bottom() + m_pickedRectTips->height() + space <= currScrnRect(mapToGlobal(absRt.bottomLeft())).bottom()) {  // 左底部外侧
    //         pt = absRt.bottomLeft() + QPoint(0, space);

    //         const QRect rt(pt, m_pickedRectTips->size());
    //         if (rt.intersects(QRect(m_bars->mapToParent(m_bars->rect().topLeft()), m_bars->rect().size()))) {
    //             const int& tipsY = absRt.bottom() + m_pickedRectTips->height() + space * 2 + m_bars->height();
    //             if (tipsY <= currScrnRect(mapToGlobal(absRt.bottomLeft())).bottom()) pt.setY(tipsY - m_pickedRectTips->height());   // tips 在 boolbar 下面
    //             else pt.setY(absRt.bottom() - space - m_pickedRectTips->height());                                                                                  // tips 在选中框的底部的内侧
    //         }

    //     } else {   // 左底部内侧
    //         pt = absRt.bottomLeft() + QPoint(space, -m_pickedRectTips->height() - space);
    //         // 这一层实测不需要判断相交，也不会相交，除非物理屏幕高度过低，也没有意义
    //     }

    //     // 同上
    //     if (mapToGlobal(pt).x() <= m_vdRect.left()) pt.setX(mapFromGlobal(m_vdRect.topLeft()).x());
    //     else if (mapToGlobal(pt).x() + m_pickedRectTips->width() >= m_vdRect.right()) pt.setX(mapFromGlobal(m_vdRect.topRight()).x() - m_pickedRectTips->width());
    // } else if (cwt == CustomWidgetType::CWT_magnifyingGlass) {

    //     const int margin = space * 3.5;
    //     const auto& pos = QCursor::pos();
    //     pt = pos + QPoint(margin, margin);
    //     const auto& mgSize = m_magnifyingGlass->rect().size();

    //     // 超过当前的底部 & 超过当前的右侧
    //     if(pos.y() + mgSize.height() + margin >= currScrnRect(pos, true).bottom()) pt.setY(pos.y() - mgSize.height() - space);
    //     if (pos.x() + mgSize.width() + margin >= currScrnRect(pos, true).right()) pt.setX(pos.x() - mgSize.width() - space);
    //     pt = mapFromGlobal(pt);

    // } else if (cwt == CustomWidgetType::CWT_point_changed_tooptip) {

    else {
        qDebug() << "unknow CustomWidgetType!";
    }

    return pt;
}

void Capture::setMovePickedRect()
{
    const auto& px = m_node.p3 - m_node.pt;
    m_node.pickedRect.translate(px);
    m_node.pt = m_node.p3;
    m_node.p1 = m_node.pickedRect.topLeft();
    m_node.p2 = m_node.pickedRect.bottomRight();
}

void Capture::setCursorShape(const OrientationType &type, const QPoint &pt)
{
    // CJ.m_cd.isShowCollimatorCursor = false;
    if (m_actType == ActionType::AT_wait) {
        if (type == OrientationType::OT_internal) {
            setCursor(Qt::SizeAllCursor);
        } else if (type == OrientationType::OT_left || type == OrientationType::OT_right) {
            setCursor(Qt::SizeHorCursor);
        } else if (type == OrientationType::OT_top || type == OrientationType::OT_bottom) {
            setCursor(Qt::SizeVerCursor);
        } else if (type == OrientationType::OT_topLeft || type == OrientationType::OT_bottomRight) {
            setCursor(Qt::SizeFDiagCursor);
        } else if (type == OrientationType::OT_topRight || type == OrientationType::OT_bottomLeft) {
            setCursor(Qt::SizeBDiagCursor);
        } else {
            // qDebug() << "---->" << int(m_actType);
            setCursor(Qt::WhatsThisCursor); // 一般都不会触发
        }
    } else if (m_actType == ActionType::AT_drawing_shap_without_text) {
        setCursor(Qt::BlankCursor);  // 隐藏光标
        // CJ.m_cd.isShowCollimatorCursor = true;
    } else if (m_actType == ActionType::AT_drawing_only_text) {
        setCursor(Qt::IBeamCursor);
        // CJ.m_cd.isShowCollimatorCursor = false;
    }
}

void Capture::preDestruction()
{
    m_mainScrn = nullptr;
    if (m_screens.size()) m_screens.clear();
    if (!m_origPix.isNull()) m_origPix = QPixmap();
    // if (!m_mosaicPix.isNull()) m_mosaicPix = QPixmap();
    if (m_bar) m_bar->deleteLater();
    // if (m_rectNodes.size()) m_rectNodes.clear();
    // if (m_magnifyingGlass) m_magnifyingGlass->deleteLater();
    // if (m_guideTips) m_guideTips->deleteLater();
    // if (m_debugLog) m_debugLog->deleteLater(); // 仅调试用
}

void Capture::onMousePress(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMousePressEvent(e);
    // showCustomWidget(m_bar);

    updateView(e);
}

void Capture::onMouseRelease(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMouseReleaseEvent(e);
    showCustomWidget(m_bar);


    updateView(e);
}


void Capture::onMouseMove(QMouseEvent *e)
{
    dealMouseMoveEvent(e);
    showCustomWidget(m_bar);
    updateView(e);
}

void Capture::onTopBar(const TopBarData &date)
{
    qDebug() << "----------->1 onBottomBar()";
    auto& type = date.type;
    if (date.tb->isCheckable()) {
        m_view->setMouseTracking(true);

        if (m_bar->dectTopBtnHasChecked()) {
            m_actType = ActionType::AT_drawing_shap_without_text; // 结合能够被按下的，默认假设为此，若是 text 下面单独赋值

            if (type == PaintType::PT_rectangle) {         m_paintNode.pst = PaintShapeType::PST_rect;
            } else if (type == PaintType::PT_ellipse) {    m_paintNode.pst = PaintShapeType::PST_ellipse;
            } else if (type == PaintType::PT_arrow) {      m_paintNode.pst = PaintShapeType::PST_arrow;
            } else if (type == PaintType::PT_pencil) {     m_paintNode.pst = PaintShapeType::PST_manual_curve;
            } else if (type == PaintType::PT_marker_pen) { m_paintNode.pst = PaintShapeType::PST_marker_pen;
            } else if (type == PaintType::PT_mosaic) {     m_paintNode.pst = PaintShapeType::PST_mosaic;
            } else if (type == PaintType::PT_text) {
                m_paintNode.pst = PaintShapeType::PST_text;
                m_actType = ActionType::AT_drawing_only_text; // 其它都默认是 ActionType::AT_drawing_shap_without_text， 故特殊，需要补一下
                setCursor(Qt::IBeamCursor);
            } else if (type == PaintType::PT_serial) { m_paintNode.pst = PaintShapeType::PST_serial;
            } else { m_paintNode.pst = PaintShapeType::PST_empty;
            }

        } else {  // 工具绘画的全部都没有选中了
            m_actType = ActionType::AT_wait;
        }

    } else {
        // 相应槽函数即可
    }

    date.printfInfo();
    ui_logDlg->plainTextEdit->update();
}

void Capture::onBottomBar(const BottomBarData &date)
{
    qDebug() << "----------->2 onBottomBar()";
    m_paintNode.id = date.id;  // fix: 选中点的时候, 不能重设这个序号
    date.printfInfo();
    ui_logDlg->plainTextEdit->update();
}

void Capture::dealMousePressEvent(QMouseEvent *e)
{
    m_view->setMouseTracking(false);
    m_node.p1 = e->pos();
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
       // qDebug() << "MousePressEvent, m_node.p1:" << m_node.p1;

    if (m_actType == ActionType::AT_wait) {

        const auto& orieType = containsForRect(m_node.pickedRect, m_node.p1);

        if (orieType == OrientationType::OT_internal) {
            m_actType = ActionType::AT_move_picked_rect;
            m_node.pt = e->pos();
            setMouseTracking(true);
        } else {
            m_actType = ActionType::AT_stretch_picked_rect;
            m_stretchPickedRectOrieType = orieType;
            m_node.pickedRect = largestRect(m_node.pickedRect, m_node.p1);
            setMouseTracking(true);
        }

    } else if (m_actType == ActionType::AT_picking_custom_rect) {

        m_view->setMouseTracking(true);
        m_bFistUse = true;

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {
    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {
    }

    m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
}

void Capture::dealMouseReleaseEvent(QMouseEvent *e)
{
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
       // qDebug() << "MouseReleaseEvent, m_node.p2:" << m_node.p2 << "m_node.pickedRect:" << m_node.pickedRect;

    if (m_actType == ActionType::AT_wait) {

    } else if (m_actType == ActionType::AT_picking_custom_rect) {
        m_node.pickedRect = CaptureHelper::rectFromTowPos(m_node.p1, m_node.p2);
        m_node.trackPos.emplace_back(m_node.p3);
        m_actType = ActionType::AT_wait;
    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {
        setMovePickedRect();

        m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
        setGrayCoverPixmap(m_node.absoluteRect);


        m_actType = ActionType::AT_wait;
    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {

        // m_node.p3 = e->pos();
        // qDebug() << "----@MouseReleas0->" << m_node.p1 << m_node.p2 << m_node.p3 << m_node.pickedRect;
        stretchRect(m_node.pickedRect, m_node.p3, m_stretchPickedRectOrieType);
        ensurePositiveSize(m_node.pickedRect);
        m_node.p1 = m_node.pickedRect.topLeft();
        m_node.p2 = m_node.pickedRect.bottomRight();
        m_actType = ActionType::AT_wait;

        m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
        setGrayCoverPixmap(m_node.absoluteRect);
    }


    m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
    m_node.p1 = m_node.p2 = QPoint(); // 完成一次操作后，就重置

    if (m_actType == ActionType::AT_wait)
        m_view->setMouseTracking(true);

}

void Capture::dealMouseMoveEvent(QMouseEvent *e)
{
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
       // qDebug() << "MouseMoveEvent, m_node.p3:" << m_node.p3 << "m_node.pickedRect:" << m_node.pickedRect;

    if (m_actType == ActionType::AT_wait) {
           const auto& orieType = containsForRect(m_node.pickedRect, m_node.p3);
           setCursorShape(orieType, m_node.p3);
    } else if (m_actType == ActionType::AT_picking_custom_rect) {

        if (m_bFistUse) {
            m_node.pickedRect = CaptureHelper::rectFromTowPos(m_node.p1, m_node.p3);
            m_node.trackPos.emplace_back(m_node.p3);
        } else {
            m_node.p2 = e->pos();
        }

        m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
        setGrayCoverPixmap(m_node.absoluteRect);

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap_without_text || m_actType == ActionType::AT_drawing_only_text) {
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {
        setMovePickedRect();

        m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
        setGrayCoverPixmap(m_node.absoluteRect);
    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {
        stretchRect(m_node.pickedRect, m_node.p3, m_stretchPickedRectOrieType);
        m_node.p1 = m_node.pickedRect.topLeft();
        m_node.p2 = m_node.pickedRect.bottomRight();

        m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
        setGrayCoverPixmap(m_node.absoluteRect);

    }

    m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
}

void Capture::updateView(QMouseEvent *e)
{
    QPoint point=e->pos();  //QGraphicsView的坐标
    QPointF scenePos = m_view->mapToScene(point);
    printfDebug(e, scenePos);
    // m_dectRect->setRect(m_node.pickedRect);
    for (const auto& it : m_redo) {
        drawShape(it, m_scene);
    }
    m_view->update();
}

void Capture::closeEvent(QCloseEvent *e)
{
    QWidget::closeEvent(e);
}
