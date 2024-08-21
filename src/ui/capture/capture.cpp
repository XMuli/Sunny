#include "capture.h"
#include "ui_capture.h"
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include "item/axesitem.h"

Capture::Capture(QWidget *parent)
    : QWidget(parent)
    , m_scene(new QGraphicsScene(this))
    , ui(new Ui::Capture)
{
    ui->setupUi(this);
    resize(1200, 900);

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

Capture::~Capture()
{
    delete ui;
    if (m_scene) m_scene->deleteLater();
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

    m_scene->addItem(item);       //添加到场景
    m_scene->clearSelection();
    // item->setSelected(true);
}
