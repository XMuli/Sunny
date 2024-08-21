#ifndef CAPTURE_H
#define CAPTURE_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QPointer>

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
    void initUI();
    void setItemProperty(QGraphicsItem* item, QString desciption);   //设置图形项的属性

private:
    QPointer<QGraphicsScene>   m_scene;

private:
    Ui::Capture *ui;
};

#endif // CAPTURE_H
