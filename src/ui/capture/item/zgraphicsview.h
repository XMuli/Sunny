#ifndef ZGRAPHICSVIEW_H
#define ZGRAPHICSVIEW_H

#include <QObject>
#include <QGraphicsView>

class ZGraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    ZGraphicsView(QWidget *parent = nullptr);

protected:
    // [核心: 窗口的绘画的坐标都是 (0, 0) 开始； 对于绝对坐标，可以考虑转换为 相对坐标来计算 ！！！ 统一]
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    // void wheelEvent(QWheelEvent *e) override;
    // void keyReleaseEvent(QKeyEvent *e) override;
    // void paintEvent(QPaintEvent *e) override;
    // void closeEvent(QCloseEvent *e) override;

signals:
    void sigMousePress(QMouseEvent *e);
    void sigMouseRelease(QMouseEvent *e);
    void sigMouseMove(QMouseEvent *e);
};

#endif // ZGRAPHICSVIEW_H
