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
    , m_dectRect(new QGraphicsRectItem())
    , m_bar(new ToolBar(nullptr))  // 使用 this 为父对象，则用后面可解透明效果 m_bar->setStyleSheet("background-color: white;");
    , m_bFistUse(false)
    , m_bAutoDetectRect(true)
    , m_HotKeyType(HotKeyType::HKT_capture)
    , m_actType(ActionType::AT_wait)
    , m_stretchPickedRectOrieType(OrientationType::OT_empty)
    , m_screens(qGuiApp->screens())
    , m_mainScrn(qGuiApp->primaryScreen())
    , m_vdRect(m_mainScrn->virtualGeometry())
{
    initUI();
    originalPixmap();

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
    m_bar->show();
    m_bar->raise();
    m_bar->move(300, 300);

    connect(m_view, &ZGraphicsView::sigMousePress, this, &Capture::onMousePress);
    connect(m_view, &ZGraphicsView::sigMouseRelease, this, &Capture::onMouseRelease);
    connect(m_view, &ZGraphicsView::sigMouseMove, this, &Capture::onMouseMove);


    //-------------------------------------------------
    if (m_actType == ActionType::AT_wait) {
        if (m_bAutoDetectRect) {
            m_actType = ActionType::AT_picking_detection_windows_rect;
            m_view->setMouseTracking(true);
        } else {
            m_actType = ActionType::AT_picking_custom_rect;
            m_view->setMouseTracking(true);
        }
    }
}

Capture::~Capture()
{
    // m_view + m_scene: The view and scene are managed by the parent, no need to delete explicitly
    if (m_bar) m_bar->deleteLater();
}

void Capture::startEnumWindowsRect()
{
    // 获取截图主窗口的自身 hwnd
    CrossHwnd osHwnd;
#if defined(Q_OS_WIN)
    HWND hWnd = reinterpret_cast<HWND>(winId());
    osHwnd.ntHWnd = hWnd;
#elif defined(Q_OS_LINUX)
#elif defined(Q_OS_MAC)
#endif

    // 获取主窗口句柄
    enumWindowsRect(m_rectNodes, osHwnd);
    rectNodesMapFromGlobal();
    firstRectNodesAssignmentNode();

    m_view->update();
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
    m_view->setDragMode(QGraphicsView::RubberBandDrag);             //设置拖动模式, 可以框选图形
    m_view->setRubberBandSelectionMode(Qt::ContainsItemShape);

    // Optionally set up initial scene size or background
    m_scene->setSceneRect(0, 0, width(), height()); // Example size
    m_view->setSceneRect(m_scene->sceneRect());


    m_dectRect->setZValue(100);           // 确保背景项在最底层
    m_dectRect->setRect(20, 20, 100, 100);
    m_dectRect->setPen(QPen(Qt::red, 2));
    m_dectRect->setBrush(Qt::NoBrush);
    m_scene->addItem(m_dectRect);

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

void Capture::originalPixmap()
{
    if (m_origPix.isNull()) {
        m_origPix =  m_mainScrn->grabWindow(qApp->desktop()->winId(), m_vdRect.x(), m_vdRect.y(), m_vdRect.width(), m_vdRect.height());
        qDebug() << "originalPixmap()， &m_origPix:" << &m_origPix << "m_origPix:" << m_origPix;

        m_bakgPixItem->setPixmap(m_origPix);
        m_bakgPixItem->setZValue(-1);           // 确保背景项在最底层
        m_scene->addItem(m_bakgPixItem);
    } else {
        m_scene->removeItem(m_bakgPixItem);   // 应该是用不上的
    }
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

    // if (!scrn) {
    //     QMessageBox::warning(nullptr, "ScreenShot::currentScreen", "Gets that the current screen is empty!");
    //     qDebug() << "Gets that the current screen is empty";
    // }

    qDebug() << "----------->scrn:" << scrn << pos;

    return scrn;
}

void Capture::firstRectNodesAssignmentNode()
{
    if (m_rectNodes.size() == 0) return;

    int level = 0;
    const bool& bTopLevel = 0; //CJ_GET("advanced.customize_ui_parameters.auto_detection_windows_rect_top_level").get<bool>();
#ifdef Q_OS_WIN
    level = bTopLevel ? 0 : m_rectNodes.size() - 1;
#elif defined(Q_OS_LINUX)
    level = bTopLevel ? m_rectNodes.size() - 1 : 0;
#elif defined(Q_OS_MAC)
#endif

    const auto& it = m_rectNodes.at(level);
    const auto& relativelyRect = xrectToQRect(it.relativelyRect);

    m_node.p1 = relativelyRect.topLeft();
    m_node.p2 = relativelyRect.bottomRight();
    m_node.p3 = relativelyRect.bottomRight();
    m_node.pickedRect = relativelyRect;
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

void Capture::printfDebug(QMouseEvent *e, QPointF scenePos)
{
#define BOOL_QSTRING(b) b ? "true" : "false"

    QString t1 = QString("Relative:(%1, %2)    Absolute:(%3, %4)\n")
                     .arg(e->x()).arg(e->y()).arg(scenePos.x()).arg(scenePos.y());

    QString t2 = QString("hasMouseTracking: %1\n"
                         "m_view->hasMouseTracking: %2\n")
                     .arg(BOOL_QSTRING(hasMouseTracking()))
                     .arg(BOOL_QSTRING(m_view->hasMouseTracking()));

    QString t3 = QString("m_bFistUse: %1    m_bAutoDetectRect: %2\n"
                         "m_HotKeyType: %3    m_actType: %4\n")
                     .arg(BOOL_QSTRING(m_bFistUse)).arg(BOOL_QSTRING(m_bAutoDetectRect))
                     .arg(hotKeyTypeToString(m_HotKeyType)).arg(actionTypeToString(m_actType));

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
          << "visible:" << m_paintNode.visible << "    " << "id:" << m_paintNode.id << "    " << "pointWidth:" << m_paintNode.pointWidth << "\n"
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

void Capture::autoDisableUndoAndRedo()
{
    const bool bUndoDisable = m_redo.size() > 0 ? false : true;
    const bool bRedoDisable = m_undo.size() > 0 ? false : true;
    emit sigAutoDisableUndoAndRedo(bUndoDisable, bRedoDisable);

    qDebug() << "----#c-->m_undo.size():" << m_undo.size() << "m_redo.size():" << m_redo.size() << bUndoDisable << bRedoDisable;
}

void Capture::onMousePress(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMousePressEvent(e);

    updateView(e);
}

void Capture::onMouseRelease(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMouseReleaseEvent(e);


    updateView(e);
}


void Capture::onMouseMove(QMouseEvent *e)
{
    dealMouseMoveEvent(e);
    updateView(e);
}

void Capture::onTopBar(const TopBarData &date)
{
    static PaintType paintType = PaintType::PT_rectangle;

    qDebug() << "----------->1 onBottomBar()";
    auto& type = date.type;
    if (date.tb->isCheckable()) {

        if (m_bar->dectTopBtnHasChecked()) {
            m_view->setMouseTracking(true);

            if (type != PaintType::PT_extract_text && type != PaintType::PT_img_translate) {
                m_actType = ActionType::AT_drawing_shap; // 结合能够被按下的，默认假设为此，若是 text 下面单独赋值
                setCursor(Qt::BlankCursor);  // 隐藏光标
                // CJ.m_cd.isShowCollimatorCursor = true;
            }

            if (paintType == PaintType::PT_img_translate && type != PaintType::PT_img_translate) {
                // m_imgTransGenPix = QPixmap();
            } /*else if (paintType == PaintType::PT_ocr && type != PaintType::PT_ocr) {
                update();
            }*/


            if (type == PaintType::PT_rectangle) {         m_paintNode.pst = PaintShapeType::PST_rect;
            } else if (type == PaintType::PT_ellipse) {    m_paintNode.pst = PaintShapeType::PST_ellipse;
            } else if (type == PaintType::PT_arrow) {      m_paintNode.pst = PaintShapeType::PST_arrow;
            } else if (type == PaintType::PT_pencil) {     m_paintNode.pst = PaintShapeType::PST_manual_curve;
            } else if (type == PaintType::PT_marker_pen) { m_paintNode.pst = PaintShapeType::PST_marker_pen;
            } else if (type == PaintType::PT_mosaic) {     m_paintNode.pst = PaintShapeType::PST_mosaic;
            } else if (type == PaintType::PT_text) {
                m_paintNode.pst = PaintShapeType::PST_text;
                m_actType = ActionType::AT_drawing_text; // 其它都默认是 ActionType::AT_drawing_shap， 故特殊，需要补一下
                setCursor(Qt::IBeamCursor);
                // CJ.m_cd.isShowCollimatorCursor = false;
            } else if (type == PaintType::PT_serial) { m_paintNode.pst = PaintShapeType::PST_serial;
            } else { m_paintNode.pst = PaintShapeType::PST_empty;
            }

        } else {  // 工具绘画的全部都没有选中了
            // // fix: 文本编辑框有内容，但点击了取消绘画文本
            // if (type == PaintType::PT_text && m_edit->isVisible()) {
            //     m_paintNode.editType = EditType::ET_finish;
            //     m_edit->clearFocus();
            //     if (!m_edit->toPlainText().isEmpty()) {  // 不为空, 此时则直接入栈 push_back

            //         m_paintNode.node.absoluteRect = QRect(m_node.pt, m_edit->rect().size());
            //         m_paintNode.xTextEdit = showCreatorRichText(m_edit->document(), m_paintNode.node.absoluteRect, this);
            //         qDebug() << "------$4--->m_edit->rect():" << m_edit->rect() << "m_paintNode.node.absoluteRect:" << m_paintNode.node.absoluteRect << "m_paintNode.xTextEdit:" << m_paintNode.xTextEdit;
            //         m_edit->hide();
            //         m_redo.push_back(m_paintNode);
            //         autoDisableUndoAndRedo();
            //     }
            //     m_edit->setText("");
            //     m_edit->hide();
            // }

            m_actType = ActionType::AT_wait;
            m_view->setMouseTracking(true);
        }

    } else {
        // 相应对应的槽函数
        // if (type == PaintType::PT_ocr) {
        //     btnOCR();
        // } else if (type == PaintType::PT_pin) {
        //     btnPin();
        // } else if (type == PaintType::PT_undo) {
        //     btnUndo();
        //     update();
        //     qDebug() << "----#a-->m_undo.size():" << m_undo.size() << "m_redo.size():" << m_redo.size();
        // } else if (type == PaintType::PT_redo) {
        //     btnRedo();
        //     update();
        //     qDebug() << "----#b-->m_undo.size():" << m_undo.size() << "m_redo.size():" << m_redo.size();
        // } else if (type == PaintType::PT_save) {
        //     btnSave();
        // } else if (type == PaintType::PT_cancel) {
        //     btnCancel();
        // } else if (type == PaintType::PT_finish) {
        //     btnFinish();
        // } else {
        //     qDebug() << "type is unknow PaintType!";
        // }
    }

    // 优化, 不使用马赛克功能时候，就释放相关内存
    paintType = type;
    date.printfInfo();
    ui_logDlg->plainTextEdit->updateGeometry();
}

void Capture::onBottomBar(const BottomBarData &date)
{
    qDebug() << "----------->2 onBottomBar()";
    m_paintNode.id = date.id;  // fix: 选中点的时候, 不能重设这个序号
    date.printfInfo();
    ui_logDlg->plainTextEdit->updateGeometry();
}

void Capture::dealMousePressEvent(QMouseEvent *e)
{
    m_view->setMouseTracking(false);
    m_node.p1 = e->pos();
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
    //    qDebug() << "MousePressEvent, m_node.p1:" << m_node.p1;

    if (m_actType == ActionType::AT_wait) {
        const auto& orieType = containsForRect(m_node.pickedRect, m_node.p1);

        if (orieType == OrientationType::OT_internal) {
            m_actType = ActionType::AT_move_picked_rect;
            m_node.pt = e->pos();
            m_view->setMouseTracking(true);
        } else {
            m_actType = ActionType::AT_stretch_picked_rect;
            m_stretchPickedRectOrieType = orieType;
            m_node.pickedRect = largestRect(m_node.pickedRect, m_node.p1);
            m_view->setMouseTracking(true);
        }

    } else if (m_actType == ActionType::AT_picking_custom_rect) {
        m_view->setMouseTracking(true);
        m_bFistUse = true;

        // if (m_HotKeyType == HotKeyType::HKT_custom_capture) {
        //     const bool& customSizeEnable = CJ_GET("interface.custom_size_enable");
        //     const bool& topleftEnable = CJ_GET("interface.topleft_enable");
        //     const bool& sizeEnable = CJ_GET("interface.size_enable");

        //     if (customSizeEnable) {

        //         if (topleftEnable)
        //             m_node.p1 = QPoint(CJ_GET("interface.custom_rect_left").get<int>(), CJ_GET("interface.custom_rect_top").get<int>());

        //         if (sizeEnable) {
        //             m_node.pickedRect = QRect(m_node.p1, QSize(CJ_GET("interface.custom_rect_width").get<int>(), CJ_GET("interface.custom_rect_height").get<int>()));
        //             m_node.absoluteRect = m_node.pickedRect;
        //             m_node.p2 = m_node.p3 = m_node.pickedRect.bottomRight();
        //         }
        //     }
        // }

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
        m_node.pt = e->pos();
        m_view->setMouseTracking(true);
        m_bFistUse = true;
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap || m_actType == ActionType::AT_drawing_text) {
        m_view->setMouseTracking(false);
        m_node.trackPos.clear();
        m_node.trackPos.emplace_back(m_node.p3);
        // m_paintNode.node = m_node;
        // m_paintNode.visible = true;

        // // 序号自增加
        // if (m_paintNode.pst == PaintShapeType::PST_serial) {
        //     if (m_paintNode.id == 0) {
        //         m_paintNode.serialNode.number++;
        //     } else if (m_paintNode.id == 1) {
        //         QChar serialChar = m_paintNode.serialNode.letter.unicode() + 1;
        //         m_paintNode.serialNode.letter = serialChar;
        //     }
        // } else if (m_paintNode.pst == PaintShapeType::PST_mosaic) {
        //     setMosaicPix();  // 此刻需要准备好马赛克的原始素材，无论是 move/release 都是需要它
        // } else if (m_paintNode.pst == PaintShapeType::PST_text) {

        //     if (m_paintNode.editType == EditType::ET_nullptr) { // 为 nullptr， 则初次创建
        //         //                m_edit = new XTextEdit(this);

        //         qDebug() << "----#3.0----->m_edit:" << m_edit;
        //         m_edit->show();
        //         m_edit->move(m_node.p1);
        //         m_edit->setFocus();
        //         m_paintNode.editType = EditType::ET_generated;

        //         qDebug() << "----#3.1----->m_edit->hasFocus():" << m_edit->hasFocus();
        //     }
        // }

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
    //    qDebug() << "MouseReleaseEvent, m_node.p2:" << m_node.p2 << "m_node.pickedRect:" << m_node.pickedRect;

    if (m_actType == ActionType::AT_wait) {

            // case HotKeyType::HKT_ocr_capture:
            // case HotKeyType::HKT_image_transltae_capture:
        if (m_node.pickedRect.isValid() && m_HotKeyType == HotKeyType::HKT_ocr_capture) {
            // btnOCR();
        }
    } else if (m_actType == ActionType::AT_picking_custom_rect) {
        m_node.pickedRect = CaptureHelper::rectFromTowPos(m_node.p1, m_node.p2);
        m_node.trackPos.emplace_back(m_node.p3);
        m_actType = ActionType::AT_wait;
    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {

        m_node.pickedRect = CaptureHelper::rectFromTowPos(m_node.p1, m_node.p2);
        // 此时已经滑动和已经被按下过了，所以一定是结束的标记
        if (allowableRangeErrorForPoint(m_node.p1, m_node.p2)) {
            firstRectNodesAssignmentNode();
        }

        m_actType = ActionType::AT_wait;
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap || m_actType == ActionType::AT_drawing_text) {
        m_node.trackPos.emplace_back(m_node.p3);
        // 点位确定了之后，再来 push_bach
        m_paintNode.node = m_node;
        m_paintNode.visible = false;

        if (m_paintNode.pst == PaintShapeType::PST_mosaic) {
            // stashMosaicPixmap();
        } else if (m_paintNode.pst == PaintShapeType::PST_text) {


            // if (m_paintNode.editType == EditType::ET_generated) {
            //     m_node.pt = m_node.p2; // 保留之前的位置位置
            //     m_paintNode.editType = EditType::ET_editing;
            // } else if (m_paintNode.editType == EditType::ET_editing) {

            //     if (!m_edit->rect().contains(m_node.p2)) { // 点击在其外面，则此是旧的已经完成;

            //         m_paintNode.editType = EditType::ET_finish;
            //         m_edit->clearFocus();
            //         if (!m_edit->toPlainText().isEmpty()) {  // 不为空, 此时则直接入栈 push_back

            //             m_paintNode.node.absoluteRect = QRect(m_node.pt, m_edit->rect().size());
            //             m_paintNode.xTextEdit = showCreatorRichText(m_edit->document(), m_paintNode.node.absoluteRect, this);
            //             qDebug() << "------$4--->m_edit->rect():" << m_edit->rect() << "m_paintNode.node.absoluteRect:" << m_paintNode.node.absoluteRect << "m_paintNode.xTextEdit:" << m_paintNode.xTextEdit;
            //             m_edit->hide();
            //             m_redo.push_back(m_paintNode);
            //             autoDisableUndoAndRedo();
            //         }

            //         //                    m_edit->document()->clear();
            //         m_edit->setText("");

            //     } else {
            //         // 点击在其里面则继续，属无事发生; 继续编辑当前的编辑框的文本
            //         m_edit->move(m_node.pt);
            //     }

            // } else if (m_paintNode.editType == EditType::ET_finish) {
            // } else {
            //     qDebug() << "m_paintNode.editType is ET_nullptr or other?";
            // }
        }


        m_paintNode.node = m_node;
        m_paintNode.visible = false;

        m_redo.push_back(m_paintNode);
        autoDisableUndoAndRedo();

        // 归零可能会干扰下次操作的一些参数
        // m_node.trackPos.clear();
        // if (m_paintNode.editType == EditType::ET_finish) m_paintNode.editType = EditType::ET_nullptr;
        // m_paintNode.pixmap = QPixmap();    // fix: push_back 时候永远是最新的一个
        // qDebug() << "m_redo:" << m_redo.size();

        m_view->setMouseTracking(m_paintNode.pst == PaintShapeType::PST_text ? false : true);
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {
        // setMovePickedRect();
        // m_view->setMouseTracking(true);
        // m_actType = ActionType::AT_wait;
    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {
        m_node.p3 = e->pos();
        qDebug() << "----@MouseReleas0->" << m_node.p1 << m_node.p2 << m_node.p3 << m_node.pickedRect;
        stretchRect(m_node.pickedRect, m_node.p3, m_stretchPickedRectOrieType);
        ensurePositiveSize(m_node.pickedRect);
        m_node.p1 = m_node.pickedRect.topLeft();
        m_node.p2 = m_node.pickedRect.bottomRight();
        m_actType = ActionType::AT_wait;
    }

    m_node.absoluteRect = toAbsoluteRect(m_node.pickedRect);
    m_node.p1 = m_node.p2 = QPoint(); // 完成一次操作后，就重置


    // // OCR 和 ImgTrans 也具有这两个快捷键，所以在这里判断一次
    // if (m_actType == ActionType::AT_wait && m_node.pickedRect.isValid()) {
    //     if (m_HotKeyType == HotKeyType::HKT_ocr_capture) {
    //         btnOCR();
    //     } else if (m_HotKeyType == HotKeyType::HKT_image_transltae_capture) {
    //         m_bars->runImgTranslate();
    //         // onPaintBtnRelease(PaintType::PT_img_translate, true);
    //     } else {
    //         qDebug() << "m_actType is not HKT_ocr_capture or HKT_image_transltae_capture!";
    //     }
    // }
}

void Capture::dealMouseMoveEvent(QMouseEvent *e)
{
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
    //    qDebug() << "MouseMoveEvent, m_node.p3:" << m_node.p3 << "m_node.pickedRect:" << m_node.pickedRect;

    if (m_actType == ActionType::AT_wait) {
        const auto& orieType = containsForRect(m_node.pickedRect, m_node.p3);
        // setCursorShape(orieType, m_node.p3);
    } else if (m_actType == ActionType::AT_picking_custom_rect) {

        if (m_bFistUse) {
            m_node.pickedRect = CaptureHelper::rectFromTowPos(m_node.p1, m_node.p3);
            m_node.trackPos.emplace_back(m_node.p3);
        } else {
            m_node.p1 = e->pos();
        }

    } else if (m_actType == ActionType::AT_picking_detection_windows_rect) {
        if (m_bFistUse) {
            if (!allowableRangeErrorForPoint(m_node.p3, m_node.pt)) {
                m_actType = ActionType::AT_picking_custom_rect;
            }
        } else {

            startEnumWindowsRect();
            // // 获取截图主窗口的自身 hwnd
            // CrossHwnd osHwnd;
            // #if defined(Q_OS_WIN)
            //     HWND hWnd = reinterpret_cast<HWND>(winId());
            //     osHwnd.ntHWnd = hWnd;
            // #elif defined(Q_OS_LINUX)
            // #elif defined(Q_OS_MAC)
            // #endif

            // // 获取主窗口句柄

            // enumWindowsRect(m_rectNodes, osHwnd);
            // rectNodesMapFromGlobal();
            // firstRectNodesAssignmentNode();

        }
    } else if (m_actType == ActionType::AT_select_picked_rect) {
    } else if (m_actType == ActionType::AT_select_drawn_shape) {
    } else if (m_actType == ActionType::AT_drawing_shap || m_actType == ActionType::AT_drawing_text) {
        // if (m_paintNode.visible)
        //     m_node.trackPos.emplace_back(m_node.p3);

        // const auto& orieType = containsForRect(m_node.pickedRect, m_node.p3);
        // // const auto& orieType = containsForRect(m_vdRect, m_node.p3);
        // setCursorShape(orieType, m_node.p3);
        // m_paintNode.node = m_node;

        // if (m_paintNode.pst == PaintShapeType::PST_mosaic) {
        //     stashMosaicPixmap();
        // } else if (m_paintNode.pst == PaintShapeType::PST_text) {

        //     if (!m_edit || !m_edit->isVisible()) return;
        //     if (m_paintNode.editType == EditType::ET_generated)
        //         m_edit->move(m_node.p3);
        // }

        // qDebug() << "----->m_node.trackPos:" << m_node.trackPos.size();
    } else if (m_actType == ActionType::AT_move_drawn_shape) {
    } else if (m_actType == ActionType::AT_move_picked_rect) {
        // setMovePickedRect();
    } else if (m_actType == ActionType::AT_stretch_drawn_shape) {
    } else if (m_actType == ActionType::AT_stretch_picked_rect) {
        stretchRect(m_node.pickedRect, m_node.p3, m_stretchPickedRectOrieType);
        m_node.p1 = m_node.pickedRect.topLeft();
        m_node.p2 = m_node.pickedRect.bottomRight();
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




const QRect xrectToQRect(const XRECT &rect)
{
    return QRect(rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top);
}
