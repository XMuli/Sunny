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
#include <QResizeEvent>
#include <QString>
#include <QDebug>
#include "item/zgraphicsview.h"
#include "./tool_bar/toolbar.h"
#include "./colorlens/colorlens.h"
#include "./helper/capturehelper.h"
#include "../../process/ocr/online_ocr/nettencent.h"
#include "communication.h"
#include "windowsrect.h" // 引用位置在 Qt 库之后，避免 x11 库冲突

namespace Ui {
class CaptureLogDlg;
}

class GraphicsTextItem;
class Capture : public QWidget
{
    Q_OBJECT
public:
    explicit Capture(QWidget *parent = nullptr);
    virtual ~Capture();

    void startEnumWindowsRect();  // 自动捕捉遍历所有窗口
    ActionType actionType() const;
    QPixmap origPixCopy(const QRect &rect);
    PaintNode paintNode() const;
    void autoSerialIncrease();

signals:
    void sigAutoDisableUndoAndRedo(const bool& undoDisable, const bool& redoDisable);
    void sigBottomBarUIChanged(const BottomBarOtherData& date);
    void sigFontPtChanged(int pt); // 文本编辑框的字号磅数发生改变

private slots:
    void onMousePressEvent(QMouseEvent *e);     // 实际的此函数的重载鼠标相关
    void onMouseReleaseEvent(QMouseEvent *e);
    void onMouseMoveEvent(QMouseEvent *e);
    void onMouseDoubleClickEvent(QMouseEvent *e);
    void onKeyReleaseEvent(QKeyEvent *e);
    void onWheelEvent(QWheelEvent *e);
    void onCloseEvent(QCloseEvent *e);

    void onTopBar(const TopBarData& date);
    void onBottomBar(const BottomBarData& da);
    void onBottomBarOther(const BottomBarOtherData& da);

    void onImgTransFinshed(const QString& path);   // 图片翻译为图片保存成功

private:
    void dealMouseButton(QMouseEvent *e);
    void dealMousePress(QMouseEvent *e);
    void dealMouseRelease(QMouseEvent *e);
    void dealMouseMove(QMouseEvent *e);
    void updateView(QMouseEvent *e);          // 更新其所在的显示区域。类似于 paintEvent 实时刷新
    void adjustPickedRect(QKeyEvent* e);      // Move or Stretch

    QString imageSavePath(const ImageSaveType& types);
    bool imageSave(const QString& path, const bool& bClose = true);
    QPixmap finishPixmap();
    void imageQuickSave();

    void isDarkThemeChangeQss();


protected:
    void resizeEvent(QResizeEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;

private:
    void initUI();
    void initConnect();
    void setWindowsSize();
    void setGrayCoverPixmap();
    void setImgTransPixmap();
    void setDrawSunnyBorder();
    void setDrawCrosshair();
    void setAutoDisableUndoAndRedo();

    void onScrollCapture();   // 滚动
    void onImgTrans();        // 图片翻译
    void onExtractText();     // OCR
    void onUndo();
    void onRedo();
    void onCancel();
    void onPin();
    void onSave();
    void onCopy();

    void setColorLensVisible();

    // QGraphicsScene 相关
    void setItemProperty(QGraphicsItem* item);   //设置图形项的属性
    void addGraphicsShapeItem();
    void setGraphicsShapeItem(const bool stacked);
    void updateLastShapeItem();
    GraphicsTextItem* lastTextItem();
    void autoRemovelLastIsText();
    void autoCurScrnScaleFontPoint(const QPointF &pt);
    // 中间过程计算
    void setMovePickedRect();
    void setCursorShape(const MyOrientationType &type, const QPoint &pt);
    void showCustomWidget(QWidget* w);
    QPoint customWidgetShowPositionRule(const CustomWidgetType& cwt);
    // 自动窗口识别
    void rectNodesMapFromGlobal();
    void firstRectNodesAssignmentNode();  // 枚举遍历的窗口信息，将第一个赋值给 m_paintNode.m_paintNode.node
    //
    void preDestruction();             // 销毁对象之前的清理工作
    // 调试相关
    void printfDebug(QMouseEvent *e, QPointF scenePos);

private:
    Ui::CaptureLogDlg*            ui_logDlg;
    ZGraphicsView*                m_view;
    QGraphicsScene*               m_scene;
    QGraphicsPathItem*            m_garyItem;
    QGraphicsPixmapItem*          m_imgTransItem;      // 专门用来显示一张图片的
    QGraphicsPathItem*            m_borderItem;
    QGraphicsPathItem*            m_crosshairItem;
    QAbstractGraphicsShapeItem*   m_item;               // press-创建新的 item； move-更改其尺寸和大小； release-添加进 scene
    QPointer<ToolBar>             m_bar;
    QPointer<ColorLens>           m_colorLens;          // 取色器+放大镜

    QList<QScreen *>              m_screens;
    QScreen*                      m_mainScrn;
    QPixmap                       m_origPix;            // 原始象图, 初次赋值后，设计为只读模式
    QRect                         m_vdRect;             // virtual Desktop Rect;
    QRectF                        m_pickRt;             // 捕获窗口此矩形和位置

    bool                          m_bFistUse;           // true-已经按下; false-还没有按过 是否按下过第一次
    bool                          m_bAutoDetectRect;    // 是否自动监测矩形
    MyOrientationType             m_stretchPickedRectOrieType;
    std::vector<RectNode>         m_rectNodes;
    ActionType                    m_actType;            // 当前的操作状态
    PaintNode                     m_paintNode;          // 当前绘画元素
    std::vector<PaintNode>        m_undo;               // 撤销-图案元素
    std::vector<PaintNode>        m_redo;               // 重做-图案元素
    NetTencent                    m_netTencent;
    void hideBorderItem();
};

const QRect xrectToQRect(const XRECT &rect);

#endif // CAPTURE_H
