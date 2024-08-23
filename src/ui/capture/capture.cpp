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
    , m_bar(new ToolBar(nullptr))  // 使用 this 为父对象，则用后面可解透明效果 m_bar->setStyleSheet("background-color: white;");
    , m_bFistUse(true)
    , m_bAutoDetectRect(true)
    , m_actType(ActionType::AT_wait)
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
    logDlg->setStyleSheet("background-color: gray;");
    logDlg->resize(600, 1000);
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
            setMouseTracking(true);
        } else {
            m_actType = ActionType::AT_picking_custom_rect;
            setMouseTracking(true);
        }
    }
}

Capture::~Capture()
{
    // m_view + m_scene: The view and scene are managed by the parent, no need to delete explicitly
    if (m_bar) m_bar->deleteLater();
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

    // Create ResizableGraphicsItem
    QGraphicsRectItem* rectItem = new QGraphicsRectItem();
    setItemProperty(rectItem, "矩形");
    rectItem->setRect(0, 0, 100, 100);
    rectItem->setBrush(Qt::blue);
    m_scene->addItem(rectItem);

    // Add AxesItem to the scene
    AxesItem* axesItem = new AxesItem();
    m_scene->addItem(axesItem);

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
        // m_scene->removeItem(m_bakgPixItem);   // 应该是用不上的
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

void Capture::onMousePress(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMousePressEvent(e);

}

void Capture::onMouseRelease(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    dealMouseReleaseEvent(e);
}

void Capture::onMouseMove(QMouseEvent *e)
{
    QPoint point=e->pos();  //QGraphicsView的坐标
    QPointF scenePos = m_view->mapToScene(point);
    dealMouseMoveEvent(e);

    {
        #define BOOL_QSTRING(b) b ? "true" : "false"

        QString t1 = QString("Relative: (%1, %2)   Absolute: (%3, %4)\n"
                             "m_bFistUse:%5  m_bAutoDetectRect:%6 m_actType:%7\n")
                         .arg(e->x()).arg(e->y()).arg(scenePos.x()).arg(scenePos.y())
                         .arg(m_bFistUse).arg(BOOL_QSTRING(m_bAutoDetectRect)).arg(actionTypeToString(m_actType));

        QString t2 = QString("hasMouseTracking:%1\n"
                             "m_view->hasMouseTracking:%2\n")
                         .arg(BOOL_QSTRING(hasMouseTracking()))
                         .arg(BOOL_QSTRING(m_view->hasMouseTracking()));
        ui_logDlg->plainTextEdit->setPlainText(t1 + t2);

    }

}

void Capture::dealMousePressEvent(QMouseEvent *e)
{
    m_view->setMouseTracking(false);
    setMouseTracking(false);
    m_node.p1 = e->pos();
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
}

void Capture::dealMouseReleaseEvent(QMouseEvent *e)
{
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
}

void Capture::dealMouseMoveEvent(QMouseEvent *e)
{
    m_node.p2 = e->pos();
    m_node.p3 = e->pos();
}

