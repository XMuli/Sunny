#ifndef GRAPHICSTEXTITEM_H
#define GRAPHICSTEXTITEM_H

#include <QGraphicsItem>
#include <QDebug>
#include <QInputEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QGraphicsSceneMouseEvent>
#include <QTextDocument>
#include <QTextCursor>
#include <QPlainTextDocumentLayout>
#include <QTimer>

enum TextStyle {
    TextStyleNone        = 0x0,      // 无样式
    TextStyleBold        = 0x1,      // 粗体
    TextStyleItalic      = 0x2,      // 斜体
    TextStyleOutline     = 0x4,      // 轮廓/描边
    TextStyleUnderline   = 0x8,      // 下划线
    TextStyleStrikeout   = 0x10      // 删除线
};
Q_DECLARE_METATYPE(TextStyle)                     // 可以被 QVariant 类型存储
Q_DECLARE_FLAGS(TextStyles, TextStyle)            // 枚举 TextStyle 生成宏 TextStyles
Q_DECLARE_OPERATORS_FOR_FLAGS(TextStyles)         // 重载宏 TextStyles 的 |() 函数

class GraphicsTextItem : public QObject, public QAbstractGraphicsShapeItem
{
    Q_OBJECT
public:
    GraphicsTextItem(const QString &text = "", QAbstractGraphicsShapeItem *parent = nullptr);

    // QGraphicsItem interface
public:
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;
    QTextDocument *textDocument() const;
    void setTextFont(const QFont &newFont);
    void setTextCharFormat(const TextStyles& styles);
    void setTextColor(const QColor& color);


protected:
    void focusOutEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void inputMethodEvent(QInputMethodEvent *event) override;                           // 重写 输入法事件（中文）
    QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;               // 修复 中文输入框的位置不正确
    // QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;     // 字符事件(英文）

private slots:
    void test();
    void calcCursorPos();
    void cursorFlag();

private:
    QString        m_text;
    QTextDocument* m_textDocument;
    QTextCursor*   m_textCursor;
    QRectF         m_boundingRect;
    QFont          m_font;
    QColor         m_color;
    QTimer         m_timer; //光标闪烁计时
    QPointF        m_textCursorPos1; //光标线段p1点
    QPointF        m_textCursorPos2; //光标线段p2点
    bool           m_isDisplayTextCursor; //是否显示文本光标
    bool           m_isEditing;   //是否编辑状态
};

#endif // GRAPHICSTEXTITEM_H
