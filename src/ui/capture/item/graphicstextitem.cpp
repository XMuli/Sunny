#include "graphicstextitem.h"
#include <QGuiApplication>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QTextBlock>
#include <QInputMethod>
#include <Qt>
#include <QClipboard>

static void qt_graphicsItem_highlightSelected(
    QGraphicsItem *item, QPainter *painter, const QStyleOptionGraphicsItem *option)
{
    const QRectF murect = painter->transform().mapRect(QRectF(0, 0, 1, 1));
    if (qFuzzyIsNull(qMax(murect.width(), murect.height())))
        return;

    const QRectF mbrect = painter->transform().mapRect(item->boundingRect());
    if (qMin(mbrect.width(), mbrect.height()) < qreal(1.0))
        return;

    qreal itemPenWidth;
    switch (item->type()) {
    case QGraphicsEllipseItem::Type:
        itemPenWidth = static_cast<QGraphicsEllipseItem *>(item)->pen().widthF();
        break;
    case QGraphicsPathItem::Type:
        itemPenWidth = static_cast<QGraphicsPathItem *>(item)->pen().widthF();
        break;
    case QGraphicsPolygonItem::Type:
        itemPenWidth = static_cast<QGraphicsPolygonItem *>(item)->pen().widthF();
        break;
    case QGraphicsRectItem::Type:
        itemPenWidth = static_cast<QGraphicsRectItem *>(item)->pen().widthF();
        break;
    case QGraphicsSimpleTextItem::Type:
        itemPenWidth = static_cast<QGraphicsSimpleTextItem *>(item)->pen().widthF();
        break;
    case QGraphicsLineItem::Type:
        itemPenWidth = static_cast<QGraphicsLineItem *>(item)->pen().widthF();
        break;
    default:
        itemPenWidth = 1.0;
    }
    const qreal pad = itemPenWidth / 2;

    const qreal penWidth = 0; // cosmetic pen

    const QColor fgcolor = option->palette.windowText().color();
    const QColor bgcolor( // ensure good contrast against fgcolor
        fgcolor.red()   > 127 ? 0 : 255,
        fgcolor.green() > 127 ? 0 : 255,
        fgcolor.blue()  > 127 ? 0 : 255);

    painter->setPen(QPen(bgcolor, penWidth, Qt::SolidLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(item->boundingRect().adjusted(pad, pad, -pad, -pad));

    painter->setPen(QPen(option->palette.windowText(), 0, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(item->boundingRect().adjusted(pad, pad, -pad, -pad));
}


GraphicsTextItem::GraphicsTextItem(const QString &text, QAbstractGraphicsShapeItem *parent)
    : QAbstractGraphicsShapeItem(parent)
    , m_text(text)
    , m_textDocument(nullptr)
    , m_textCursor(nullptr)
    , m_color(Qt::red)
    , m_isEditing(true)
{
    m_isDisplayTextCursor = true;

    m_textDocument = new QTextDocument(this);
    m_textDocument->setDefaultFont(m_font);

    m_textCursor = new QTextCursor(m_textDocument);
    m_textCursor->insertText(m_text);
    m_boundingRect.setSize(QSizeF(400, m_textDocument->size().height()));

    m_timer.setInterval(500);
    m_timer.start();
    setFlags(ItemIsMovable | ItemIsSelectable | ItemIsFocusable | ItemAcceptsInputMethod);

    connect(m_textDocument, &QTextDocument::contentsChanged, this, &GraphicsTextItem::test);
    connect(m_textDocument, &QTextDocument::contentsChanged, this, &GraphicsTextItem::calcCursorPos);
    connect(&m_timer, &QTimer::timeout, this, &GraphicsTextItem::cursorFlag);
}

QRectF GraphicsTextItem::boundingRect() const
{
    return m_boundingRect;
}

void GraphicsTextItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(widget)
    // painter->save();
    // painter->setPen(QPen(Qt::green, 2));  // 改变的是光标的颜色，因为是绘画光标；氪！
    // painter->setBrush(Qt::blue);
    m_textDocument->drawContents(painter, m_boundingRect);
    // painter->restore();

    if((option->state & QStyle::State_HasFocus) && m_isDisplayTextCursor)
        painter->drawLine(m_textCursorPos1, m_textCursorPos2);

    if(option->state & (QStyle::State_Selected  | QStyle::State_HasFocus))
        qt_graphicsItem_highlightSelected(this, painter, option);

}

void GraphicsTextItem::focusOutEvent(QFocusEvent *event)
{
    Q_UNUSED(event);
    m_isEditing = false;
    m_isDisplayTextCursor = false;
    m_timer.stop();
    setCursor(Qt::ArrowCursor);
}

void GraphicsTextItem::keyPressEvent(QKeyEvent *event)
{
    int key = event->key();
    bool modified = false;
    int add = 1;

    if (event->modifiers() & Qt::ControlModifier) {
        if (key == Qt::Key_A) {
            // Ctrl + A: 全选文本
            m_textCursor->select(QTextCursor::Document);
            QTextCharFormat fmt;
            fmt.setBackground(QBrush(QColor(0, 129, 255, 0.5 * 255))); // 设置选中状态的背景色
            m_textCursor->setCharFormat(fmt);
            modified = true;
        } else if (key == Qt::Key_C) {
            // Ctrl + C: 复制选中的文本到剪切板
            QClipboard *clipboard = QGuiApplication::clipboard();
            clipboard->setText(m_textDocument->toPlainText());
        }
    } else {

        switch (key) {
        case Qt::Key_PageUp: {
            m_font.setPointSize(m_font.pointSize() + add);
            test();
        }
        break;
        case Qt::Key_PageDown: {
            m_font.setPointSize(m_font.pointSize() - add);
            test();
        }
        break;
        case Qt::Key_Left:
            if (m_textCursor->movePosition(QTextCursor::Left)) {
                modified = true;
            }
            break;
        case Qt::Key_Right:
            if (m_textCursor->movePosition(QTextCursor::Right)) {
                modified = true;
            }
            break;
        case Qt::Key_Up:
            if (m_textCursor->movePosition(QTextCursor::Up)) {
                modified = true;
            }
            break;
        case Qt::Key_Down:
            if (m_textCursor->movePosition(QTextCursor::Down)) {
                modified = true;
            }
            break;
        case Qt::Key_Enter:
            modified = true;
            break;
        case Qt::Key_Backspace:
            m_textCursor->deletePreviousChar();
            modified = true;
            break;
        default:
            // 设置插入文字的颜色
            // QTextCharFormat format = m_textCursor->charFormat();
            // format.setForeground(m_color);
            // m_textCursor->mergeCharFormat(format);

            // qDebug() << "---------#1---->:m_color" << m_color << format
                     // << m_textCursor->charFormat();
            m_textCursor->insertText(event->text());
            modified = true;
            break;
        }

        if(modified){
            m_text = m_textDocument->toPlainText();
            calcCursorPos();
            update();
        }
    }

}

// fix: 鼠标点击时，在多行文字情况下，显示的光标位置是符合预期的
void GraphicsTextItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    m_isEditing = true; // 进入编辑状态
    m_isDisplayTextCursor = true;

    // 将点击位置映射到文档中的相对位置
    QPointF clickPos = event->pos();

    // 遍历文档中的每一个文本块（段落）
    QTextBlock block = m_textDocument->firstBlock();
    QTextCursor closestCursor = *m_textCursor; // 用来存储最近的光标位置
    double minDistance = std::numeric_limits<double>::max();

    while (block.isValid()) {
        QTextLayout *layout = block.layout();
        if (layout) {
            // 遍历当前文本块中的每一行
            for (int i = 0; i < layout->lineCount(); ++i) {
                QTextLine line = layout->lineAt(i);
                if (line.isValid()) {
                    QRectF lineRect = line.naturalTextRect();
                    lineRect.moveTop(lineRect.top() + block.layout()->position().y()); // 计算行的绝对位置

                    // 判断鼠标点击位置是否在当前行的范围内
                    if (lineRect.contains(clickPos)) {
                        int pos = line.xToCursor(clickPos.x(), QTextLine::CursorOnCharacter);
                        QTextCursor tempCursor = QTextCursor(block);
                        tempCursor.setPosition(pos + block.position());

                        // 计算当前位置和点击位置的横向距离
                        qreal cursorXPos = line.cursorToX(pos);
                        double distance = std::abs(cursorXPos - clickPos.x());

                        // 更新最近的光标位置
                        if (distance < minDistance) {
                            minDistance = distance;
                            closestCursor = tempCursor;
                        }
                    }
                }
            }
        }
        block = block.next(); // 继续遍历下一个文本块
    }

    // 将光标设置到计算出的最接近位置
    m_textCursor->setPosition(closestCursor.position());
    calcCursorPos();    // 计算光标位置
    cursorFlag();       // 显示光标
    m_timer.start();    // 光标闪烁计时
    setCursor(Qt::IBeamCursor);
    update(); // 更新视图以反映更改
}


void GraphicsTextItem::inputMethodEvent(QInputMethodEvent *event)
{
    if (event->commitString().isEmpty()) return;

    // // 设置插入文字的颜色
    // QTextCharFormat format = m_textCursor->charFormat();
    // format.setForeground(m_color);
    // m_textCursor->mergeCharFormat(format);

    // 插入输入法事件的文本
    m_textCursor->insertText(event->commitString());
    m_text = m_textDocument->toPlainText();
    calcCursorPos();
    update();
}

QVariant GraphicsTextItem::inputMethodQuery(Qt::InputMethodQuery query) const
{
    switch (query) {
    case Qt::ImCursorRectangle: {
        QRectF cursorRect(m_textCursorPos1, QSizeF(1, m_textCursorPos2.y() - m_textCursorPos1.y()));
        return cursorRect;
    }
    case Qt::ImFont:
        return m_font;
    case Qt::ImCursorPosition:
        return m_textCursor->position();
    case Qt::ImSurroundingText:
        return m_text;
    case Qt::ImCurrentSelection:
        return m_textCursor->selectedText();
    default:
        return QVariant();
    }
}


// QVariant GraphicsTextItem::itemChange(QGraphicsItem::GraphicsItemChange change, const QVariant &value)
// {
//     return QGraphicsItem::itemChange(change, value);
// }


void GraphicsTextItem::test()
{
    qDebug() << "m_font:" << m_font;
    m_textDocument->setDefaultFont(m_font);
    prepareGeometryChange();
    m_boundingRect.setSize(m_textDocument->size());
    calcCursorPos();
}

void GraphicsTextItem::calcCursorPos()
{
    int pos = m_textCursor->position();
    QString text = m_textDocument->toPlainText();

    QFontMetrics metrics(m_font);
    int pixelPosX = m_textDocument->documentMargin();
    int flag = 0; //换行符
    for (int i = 0; i < pos; ++i) {
        if( text.at(i) == '\n') {
            pixelPosX = m_textDocument->documentMargin();
            flag++;
            continue;
        }
        QChar ch = text.at(i);
        pixelPosX += metrics.width(ch);
    }
    int pixelPosY = m_textDocument->documentMargin() + /*metrics.leading() +*/ flag * (metrics.leading() + metrics.height());
    //p1
    QPointF p1(pixelPosX, pixelPosY);
    m_textCursorPos1 = p1;
    //p2
    pixelPosY = p1.y() + metrics.ascent() + metrics.descent();
    m_textCursorPos2 = QPointF(pixelPosX, pixelPosY);
}

void GraphicsTextItem::cursorFlag()
{
    m_isDisplayTextCursor = !m_isDisplayTextCursor;
    update();
}

QTextDocument *GraphicsTextItem::textDocument() const
{
    return m_textDocument;
}


void GraphicsTextItem::setTextFont(const QFont &newFont)
{
    m_font = newFont;
    // m_font.setPointSize(m_font.pointSize() - 10);
    test();
}

// #include "../capture.h"

void GraphicsTextItem::setTextCharFormat(const TextStyles &styles)
{
    // // 检查是否包含某个样式
    // bool hasBold = BottomBarOtherData::textStyles.testFlag(TextStyleBold);
    // bool hasItalic = BottomBarOtherData::textStyles.testFlag(TextStyleItalic);
    // bool hasOutline = BottomBarOtherData::textStyles.testFlag(TextStyleOutline);
    // bool hasUnderline = BottomBarOtherData::textStyles.testFlag(TextStyleUnderline);
    // bool hasStrikeout = BottomBarOtherData::textStyles.testFlag(TextStyleStrikeout);

    // // 输出结果
    // qDebug() << "Bold:" << hasBold;
    // qDebug() << "Italic:" << hasItalic;
    // qDebug() << "Outline:" << hasOutline;
    // qDebug() << "Underline:" << hasUnderline;
    // qDebug() << "Strikeout:" << hasStrikeout;

    // m_textCursor->clearSelection();
    QTextCharFormat format = m_textCursor->charFormat();
    format.setFontWeight(styles.testFlag(TextStyleBold) ? QFont::Bold : QFont::Normal);  // 设置粗体
    format.setFontItalic(styles.testFlag(TextStyleItalic));   // 设置斜体

    // 设置轮廓/描边（Qt 不直接支持轮廓，通常可以通过设置笔画宽度来模拟）
    // if (styles.testFlag(TextStyleOutline)) ;// 轮廓效果需要特殊处理，Qt 没有直接支持轮廓效果

    format.setFontUnderline(styles.testFlag(TextStyleUnderline));  // 设置下划线
    format.setFontStrikeOut(styles.testFlag(TextStyleStrikeout));  // 设置删除线

    // 应用样式到整个文档
    m_textCursor->select(QTextCursor::Document);
    m_textCursor->mergeCharFormat(format);


    // 更新视图
    prepareGeometryChange();
    m_boundingRect.setSize(m_textDocument->size());
    calcCursorPos();
}


void GraphicsTextItem::setTextColor(const QColor &color)
{
    // 设置整个文档的文本颜色
    m_color = color;
    QTextCharFormat format = m_textCursor->charFormat();
    format.setForeground(m_color); // 设置为蓝色
    m_textCursor->select(QTextCursor::Document);
    m_textCursor->mergeCharFormat(format);
    // m_textCursor->clearSelection();

    prepareGeometryChange();
    m_boundingRect.setSize(m_textDocument->size());
    calcCursorPos();
}

