#ifndef GRAPHICSARROWLINEITEM_H
#define GRAPHICSARROWLINEITEM_H

#include <QAbstractGraphicsShapeItem>

enum class ArrowLineType {
    ALT_arrow,
    ALT_line,
    ALT_arrow_double
};
Q_DECLARE_METATYPE(ArrowLineType)                     // 可以被 QVariant 类型存储
Q_DECLARE_FLAGS(ArrowLineTypes, ArrowLineType)        // 枚举 PaintType 生成宏 PaintTypeFlass

class GraphicsArrowLineItem : public QAbstractGraphicsShapeItem
{
public:

    GraphicsArrowLineItem(const ArrowLineType type);

private:
    ArrowLineType m_type;
};

#endif // GRAPHICSARROWLINEITEM_H
