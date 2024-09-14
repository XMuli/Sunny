#ifndef ZGRAPHICSVIEW_H
#define ZGRAPHICSVIEW_H

#include <QObject>
#include <QGraphicsView>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QCloseEvent>

class ZGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    ZGraphicsView(QWidget *parent = nullptr);
    virtual ~ZGraphicsView() = default;

protected:
    // [核心: 窗口的绘画的坐标都是 (0, 0) 开始； 对于绝对坐标，可以考虑转换为 相对坐标来计算 ！！！ 统一]
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    // void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void closeEvent(QCloseEvent *e) override;

signals:
    void sigMousePress(QMouseEvent *e);
    void sigMouseRelease(QMouseEvent *e);
    void sigMouseMove(QMouseEvent *e);
    void sigMouseDoubleClickEvent(QMouseEvent *e);
    void sigKeyRelease(QKeyEvent *e);
    void sigWheel(QWheelEvent *e);
    void sigClose(QCloseEvent *e);
};

#endif // ZGRAPHICSVIEW_H
