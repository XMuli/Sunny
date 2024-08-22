#ifndef CAPTURE_H
#define CAPTURE_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPointer>
#include <QScreen>
#include <QPixmap>
#include <QWidget>
#include <QScreen>
#include <QList>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QRect>
#include <QPointer>
#include <QPushButton>
#include <QString>
#include <QDebug>
#include "item/zgraphicsview.h"

class Capture : public QWidget
{
    Q_OBJECT
public:
    explicit Capture(QWidget *parent = nullptr);
    virtual ~Capture();

private:
    void initUI();
    void originalPixmap();
    QScreen* currentScreen(const QPoint &pos = QCursor::pos()) const;


    void setItemProperty(QGraphicsItem* item, QString desciption);   //设置图形项的属性

private slots:
    void onMouseMove(QMouseEvent *e);      //鼠标移动

private:
    ZGraphicsView*             m_view;
    QGraphicsScene*            m_scene;
    QGraphicsPixmapItem*       m_bakgPixItem;

    QList<QScreen *>           m_screens;
    QScreen*                   m_mainScrn;
    QPixmap                    m_origPix;            // 原始象图, 初次赋值后，设计为只读模式
    QRect                      m_vdRect;             // virtual Desktop Rect;
    // test
    QPushButton*               m_btn;  // test temp

};

#endif // CAPTURE_H
