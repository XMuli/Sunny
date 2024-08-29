#ifndef COLORLENS_H
#define COLORLENS_H

#include <QWidget>
#include <QColor>

namespace Ui {
class ColorLens;
}

// 放大镜和取色器的结合
class ColorLens : public QWidget
{
    Q_OBJECT

public:
    explicit ColorLens(QWidget *parent = nullptr);
    ~ColorLens();

    void setPixmap(const QPoint& pt, const QPixmap& origPix);
    bool bHex() const;
    void setBHex(const bool& newBHex);
    const QString colorString() const;

protected:
    void paintEvent(QPaintEvent *e) override;

private:
    Ui::ColorLens *ui;
    QColor         m_color;        // 取色器中的颜色
    bool           m_bHex;         // true-十六进制
};

#endif // COLORLENS_H
