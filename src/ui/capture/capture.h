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

namespace Ui {
class Capture;
}

class Capture : public QWidget
{
    Q_OBJECT

public:
    explicit Capture(QWidget *parent = nullptr);
    ~Capture();

private:
    void originalPixmap();

private:
    void initUI();
    QScreen* currentScreen(const QPoint &pos = QCursor::pos()) const;

    void setItemProperty(QGraphicsItem* item, QString desciption);   //设置图形项的属性

protected:
    // [核心: 窗口的绘画的坐标都是 (0, 0) 开始； 对于绝对坐标，可以考虑转换为 相对坐标来计算 ！！！ 统一]
    // void mousePressEvent(QMouseEvent *e) override;
    // void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;

private:
    QPushButton * m_btn;


private:
    Ui::Capture *ui;
    QList<QScreen *>              m_screens;
    QScreen*                      m_mainScrn;
    QPixmap                       m_origPix;            // 原始象图, 初次赋值后，设计为只读模式
    QRect                         m_vdRect;             // virtual Desktop Rect;

    QPointer<QGraphicsScene>      m_scene;
    QGraphicsPixmapItem*          m_bakgPixItem;


};

#endif // CAPTURE_H
