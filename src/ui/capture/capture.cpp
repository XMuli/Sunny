#include "capture.h"
#include "ui_capture.h"
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QApplication>
#include <QGuiApplication>
#include <QDesktopWidget>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPainter>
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
#include "item/axesitem.h"

Capture::Capture(QWidget *parent)
    : QWidget(parent)
    , m_btn(new QPushButton("this is btn", this))
    , ui(new Ui::Capture)
    , m_screens(qGuiApp->screens())
    , m_mainScrn(qGuiApp->primaryScreen())
    , m_vdRect(m_mainScrn->virtualGeometry())
    , m_scene(new QGraphicsScene(this))
    , m_bakgPixItem(new QGraphicsPixmapItem())
{
    ui->setupUi(this);
    // setAttribute(Qt::WA_DeleteOnClose, true);   // 启用这一行，关闭窗口就报错

    initUI();

    originalPixmap();

    m_btn->move(100, 100);
    m_btn->show();
    m_btn->raise();
}

Capture::~Capture()
{
    delete ui;
    if (m_scene) {
        m_scene->clearSelection();
        m_scene->clear();
        m_scene->deleteLater();
    }
}

void Capture::originalPixmap()
{
    if (m_origPix.isNull()) {
        m_origPix =  m_mainScrn->grabWindow(qApp->desktop()->winId(), m_vdRect.x(), m_vdRect.y(), m_vdRect.width(), m_vdRect.height());
        qDebug() << "originalPixmap()， &m_origPix:" << &m_origPix << "m_origPix:" << m_origPix;

        m_bakgPixItem->setPixmap(m_origPix);
        m_bakgPixItem->setZValue(-1);           // 确保背景项在最底层
        m_scene->addItem(m_bakgPixItem);
        ui->view->setScene(m_scene);
        ui->view->setGeometry(0, 0, width(), height());
    } else {
        m_scene->removeItem(m_bakgPixItem);   // 应该是用不上的
    }

}

void Capture::initUI()
{
    resize(1200, 900);

#if defined(Q_OS_WIN) ||  defined(Q_OS_LINUX)

#ifdef QT_DEBUG
    // setWindowFlags(windowFlags() | Qt::FramelessWindowHint);  // | Qt::WindowStaysOnTopHint
#else
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
#endif

    // #ifdef HALF_SCRN_DEVELOP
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
    // #endif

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

    // view + scene -------------------------------
    auto& view = ui->view;
    view->setScene(m_scene);
    // view->setCursor(Qt::CrossCursor);   //设置鼠标光标
    // view->setMouseTracking(true);       //设置鼠标跟踪
    view->setDragMode(QGraphicsView::RubberBandDrag);   //设置拖动模式, 可以框选图形
    view->setRubberBandSelectionMode(Qt::ContainsItemShape);

    view->setRenderHint(QPainter::Antialiasing);
    view->setRenderHint(QPainter::SmoothPixmapTransform);
    m_scene->setSceneRect(0, 0, size().width(), size().height());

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

void Capture::setItemProperty(QGraphicsItem *item, QString desciption)
{
    item->setFlags(QGraphicsItem::ItemIsMovable         //可移动
                   | QGraphicsItem::ItemIsSelectable    //可选中
                   | QGraphicsItem::ItemIsFocusable);   //可以获得焦点
    // item->setZValue(++frontZ);      //叠放顺序号

    // quint32 v1=QRandomGenerator::global()->bounded(boundValue);
    // quint32 v2=QRandomGenerator::global()->bounded(boundValue);
    // item->setPos(10, 10);    //在场景中的位置

    // item->setData(ItemId,++seqNum);             //图形项编号
    // item->setData(ItemDesciption,desciption);   //图形项描述

    // m_scene->addItem(item);       //添加到场景
    m_scene->clearSelection();
    // item->setSelected(true);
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

    return scrn;
}
