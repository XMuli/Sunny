#include "toolbar.h"
#include "ui/capture/tool_bar/ui_bottombar.h"
#include "ui_toolbar.h"
#include "ui_topbar.h"
#include "ui_bottombar.h"
#include <QDebug>
#include <QTimer>
#include <QTime>
#include <QMouseEvent>
#include <QVariant>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QApplication>
#include <QShortcut>
#include <QKeySequence>
#include <QFileInfo>
#include "../helper/paintbarhelper.h"
#include "../item/graphicstextitem.h"
#include "../capture.h"

ToolBar::ToolBar(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ToolBar)
    , ui_top_bar(new Ui::TopBar)
    , ui_bottom_bar(new Ui::BottomBar)
{
    ui->setupUi(this);
    ui_top_bar->setupUi(ui->topDlg);
    ui_bottom_bar->setupUi(ui->bottomDlg);

    initUI();

    qDebug() << "childrenTopBtn:" << childrenTopBtn();
    qDebug() << "childrenBottomDlg:" << childrenBottomDlg();
}

ToolBar::~ToolBar()
{
    delete ui;
    delete ui_top_bar;
    delete ui_bottom_bar;
}


void ToolBar::initUI()
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | windowFlags());

    const QSize& size = topBarIconSize();
    int type = int(PaintType::PT_rectangle);
    QList<QToolButton*> childButtons = this->findChildren<QToolButton*>();  // XToolButton
    for (auto& tb : childButtons) {
        tb->setChecked(false);
        tb->setAutoRaise(true);
        tb->setStyleSheet(szIconBtnCSS);
        tb->setContentsMargins(0, 0, 0, 0);
        if (tb->parent() == ui_bottom_bar->colorPickerDlg) {
            continue;
        } else {
            tb->setIconSize(size);
            tb->setFixedSize(size);
        }

        if (tb->parent() == ui->topDlg) {

            // {
            //     if (type == int(PaintType::PT_marker_pen)
            //         || type == int(PaintType::PT_scroll_capture)
            //         || type == int(PaintType::PT_img_translate)
            //         || type == int(PaintType::PT_pin)) {
            //         // tb->hide();
            //         tb->setDisabled(true);
            //     }
            // }

            qDebug() << "topDlg tb:" << tb << "type:" << type;
            tb->setProperty("type", type++);
            connect(tb, &QToolButton::clicked, this, &ToolBar::onTopBtn);
        }
    }

    for (auto& line : ui->topDlg->findChildren<VerLineWithSpace*>())
        line->setFixedHeight(size.height() / 2.0);

    const QStringList& fontSize = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16", "20", "24", "32", "40", "48", "60", "72"};
    ui_bottom_bar->cbb_font_size->addItems(fontSize);
    ui_bottom_bar->cbb_font_size->setCurrentText(fontSize.at(9));

    for (auto& it : childrenBottomDlg()) {
        if (it->inherits("GroupDlg")) {  // it 是 GroupDlg 或其子类的实例
            GroupDlg* w = qobject_cast<GroupDlg *>(it);
            if (w) {
                if (w != ui_bottom_bar->grp_text) w->setExclusive();   // 初始化
                else w->onlyTextEditDlg();
                connect(w, QOverload<int, bool>::of(&GroupDlg::idToggled), this, &ToolBar::onBottomBtn);
            }

        } else if (it->inherits("ColorPicker")) {
            // 对应的槽函数链接到  &ToolBar::onBottomBtn
        }
    }

    // 点击二级工具栏时，发射对应信号时候会被使用
    ui_bottom_bar->grp_rectangle->setProperty("type", int(PaintType::PT_rectangle));
    ui_bottom_bar->grp_ellipse->setProperty("type", int(PaintType::PT_ellipse));
    ui_bottom_bar->grp_arrow->setProperty("type", int(PaintType::PT_arrow));
    ui_bottom_bar->grp_marken_pen->setProperty("type", int(PaintType::PT_marker_pen));
    ui_bottom_bar->grp_mosaic->setProperty("type", int(PaintType::PT_fluzzy));
    ui_bottom_bar->grp_text->setProperty("type", int(PaintType::PT_text));
    ui_bottom_bar->grp_serial->setProperty("type", int(PaintType::PT_serial));
    ui_bottom_bar->grp_point->setProperty("type", int(PaintType::PT_point));       // 特殊？;点不应该对应 PT_point，而是 PT_pencil ？

    ui_top_bar->tbScrollCapture->setDisabled(true);
    ui_top_bar->tbScrollCapture->hide();
    // ui_top_bar->tbTranslate->hide();

// #if defined(Q_OS_WIN)
//     const bool& haveOcrDll = isSupportPaddleOCR();
//     ui_top_bar->tbOcr->setVisible(haveOcrDll);
//     ui_top_bar->widget_2->setVisible(haveOcrDll);
// #else
//     ui_top_bar->tbOcr->hide();
//     ui_top_bar->widget_2->hide();
// #endif

    #define CREATOR_QSHORTCUT(_keySequence, _tb) \
        new QShortcut(QKeySequence(_keySequence), this, [this]() { \
        static bool checked = false; \
        auto& tb = _tb; \
        if (tb->isCheckable()) { \
            checked = !tb->isChecked(); \
            tb->setChecked(checked); \
        } \
        tb->clicked(); \
    });

    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_1, ui_top_bar->tbRect)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_2, ui_top_bar->tbEllipse)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_3, ui_top_bar->tbArrow)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_4, ui_top_bar->tbPencil)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_5, ui_top_bar->tbMarkerPen)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_6, ui_top_bar->tbBlur)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_7, ui_top_bar->tbText)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_8, ui_top_bar->tbSerial)
    CREATOR_QSHORTCUT(Qt::Key_B, ui_top_bar->tbPencil)
    CREATOR_QSHORTCUT(Qt::Key_T, ui_top_bar->tbText)
    CREATOR_QSHORTCUT(Qt::Key_S, ui_top_bar->tbSerial)

    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_Z, ui_top_bar->tbUndo)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_Y, ui_top_bar->tbRedo)
    CREATOR_QSHORTCUT(Qt::Key_Escape, ui_top_bar->tbQuit)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_T, ui_top_bar->tbPin)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_S, ui_top_bar->tbSave)
    CREATOR_QSHORTCUT(Qt::CTRL + Qt::Key_C, ui_top_bar->tbCopy)

    connect(ui_bottom_bar->colorPickerDlg, &ColorPicker::sigPickedColor, this, &ToolBar::onPickedColor);
    connect(ui_bottom_bar->slider_blur, &QSlider::valueChanged, this, &ToolBar::onSliderFuzzy);
    connect(ui_bottom_bar->slider_mosaic, &QSlider::valueChanged, this, &ToolBar::onSliderFuzzy);

    connect(ui_bottom_bar->fcb_font_family, &QFontComboBox::currentFontChanged, this, &ToolBar::onFontFamily);
    connect(ui_bottom_bar->cbb_font_size, &QComboBox::currentTextChanged, this, &ToolBar::onFontSize);
    // 用户初次点击查看的效果
    ui->bottomDlg->hide();
    ui_bottom_bar->tb_arrow_bloken->hide();
    adjustSize();
}

QList<QToolButton *> ToolBar::childrenTopBtn()
{
    QList<QToolButton*> list;
    QList<QToolButton*> child = this->findChildren<QToolButton*>();  // XToolButton
    for (auto& tb : child) {
        if (tb->parent() == ui->topDlg)
            list.append(tb);
    }

    return list;
}

QList<QWidget *> ToolBar::childrenBottomDlg()
{
    QList<QWidget*> list;
    QList<GroupDlg*> child = this->findChildren<GroupDlg*>();
    for (auto& tb : child)
        list.append(tb);

    list.append(qobject_cast<QWidget*>(ui_bottom_bar->colorPickerDlg));
    return list;
}

QList<VerLineWithSpace *> ToolBar::childrenBottomDlgLine()
{
    QList<VerLineWithSpace*> child = ui->bottomDlg->findChildren<VerLineWithSpace*>();
    return child;
}

// 通过 group 来判断是哪一个 btn 处于开启状态
int ToolBar::deteBottomBtnChecked(const PaintType &type)
{
    GroupDlg *w = nullptr;

    if (type == PaintType::PT_rectangle) {
        w = ui_bottom_bar->grp_rectangle;
    } else if (type == PaintType::PT_ellipse) {
        w = ui_bottom_bar->grp_ellipse;
    } else if (type == PaintType::PT_arrow) {
        w = ui_bottom_bar->grp_arrow;
    } else if (type == PaintType::PT_pencil) {
        w = ui_bottom_bar->grp_point;
    } else if (type == PaintType::PT_marker_pen) {
        w = ui_bottom_bar->grp_marken_pen;
    } else if (type == PaintType::PT_fluzzy) {
        w = ui_bottom_bar->grp_mosaic;
    } else if (type == PaintType::PT_text) {
        w = ui_bottom_bar->grp_text;
    } else if (type == PaintType::PT_serial) {
        w = ui_bottom_bar->grp_serial;
    } else if (type == PaintType::PT_point) {
        w = ui_bottom_bar->grp_point;
    } else if (type == PaintType::PT_img_translate) {
    } else if (type == PaintType::PT_scroll_capture) {
    } else if (type == PaintType::PT_extract_text) {
    } else {
    }

    const auto& tb = w->findChildren<QToolButton*>();
    for (int i = 0; i < tb.count(); ++i) {
        if (tb.at(i)->isChecked()) return i;
    }

    return -1;
}


bool ToolBar::dectTopBtnHasChecked()
{
    for (const auto& it : childrenTopBtn()) {
        if (it->isCheckable() && it->isChecked())
            return true;
    }

    return false;
}

void ToolBar::transposePaintBar(const bool &bTranspose)
{
    auto& layout = ui->verticalLayout;
    const auto& topDlg = ui->topDlg;
    const auto& bottomDlg = ui->bottomDlg;

    layout->removeWidget(topDlg);
    layout->removeWidget(bottomDlg);

    if (bTranspose) {
        layout->addWidget(bottomDlg);
        layout->addWidget(topDlg);
    } else {
        layout->addWidget(topDlg);
        layout->addWidget(bottomDlg);
    }
}

void ToolBar::switchBottomDlg(const PaintType type, const bool colorPickVisible)
{
    // 隐藏所有 GroupDlg, 和删除所有 VerLineWithSpace 分割线
    for (auto& it : childrenBottomDlg()) it->hide();
    for (auto& it : ui->bottomDlg->findChildren<VerLineWithSpace*>()) {
        ui_bottom_bar->bottom_dlg_layout->removeWidget(it);
        it->setParent(nullptr);
        it->hide();
        it->deleteLater();
    }

// w 控件设置可见性为visible， 若 bAddLine为true则其后面添加一个垂直分割线
#define GROUPDLG_VISABLE_WITH_LINE(w, visible, bAddLine) \
    w->setVisible(visible); \
    if (bAddLine) { \
        auto& layout = ui_bottom_bar->bottom_dlg_layout; \
        addSpacerLine(layout, layout->indexOf(w) + 1); \
    }

    GroupDlg *group = nullptr;
    ui_bottom_bar->colorPickerDlg->setVisible(colorPickVisible);
    if (type == PaintType::PT_rectangle) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_rectangle, true, true);
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_point, true, true);
        group = ui_bottom_bar->grp_rectangle;
    } else if (type == PaintType::PT_ellipse) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_ellipse, true, true);
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_point, true, true);
        group = ui_bottom_bar->grp_ellipse;
    } else if (type == PaintType::PT_arrow) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_arrow, true, true);
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_point, true, true);
        group = ui_bottom_bar->grp_rectangle;
    } else if (type == PaintType::PT_pencil) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_point, true, true);
        group = ui_bottom_bar->grp_point;  // ??
    } else if (type == PaintType::PT_marker_pen) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_marken_pen, true, true);
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_point, true, true);
        group = ui_bottom_bar->grp_marken_pen;
    } else if (type == PaintType::PT_fluzzy) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_mosaic, true, false);
        group = ui_bottom_bar->grp_mosaic;
        ui_bottom_bar->colorPickerDlg->setVisible(false);

        const int id = deteBottomBtnChecked(type);
        setFuzzlySliderVisible(type, id);
    } else if (type == PaintType::PT_text) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_text, true, true);
        group = ui_bottom_bar->grp_text;
    } else if (type == PaintType::PT_serial) {
        GROUPDLG_VISABLE_WITH_LINE(ui_bottom_bar->grp_serial, true, true);
        group = ui_bottom_bar->grp_serial;
    } else if (type == PaintType::PT_point) {
        group = ui_bottom_bar->grp_point;
    } else if (type == PaintType::PT_img_translate) {
    } else if (type == PaintType::PT_scroll_capture) {
    } else if (type == PaintType::PT_extract_text) {
    } else {
    }


    const int id = deteBottomBtnChecked(type);
    emit sigBottomBar(BottomBarData(type, id, true, group, nullptr)); // 实际只有 id 被使用到了
}

// 自动切换模糊组件的 滚动条显示
void ToolBar::setFuzzlySliderVisible(PaintType type, int id)
{
    if (type != PaintType::PT_fluzzy) return;

    bool bulrVisible = false;
    bool mosaicVisible = false;
    if (id == 0) bulrVisible = true;
    else if (id == 1) mosaicVisible = true;

    ui_bottom_bar->slider_blur->setVisible(bulrVisible);
    int blurSpace = bulrVisible ? 10 : 0;
    ui_bottom_bar->space_blur->changeSize(blurSpace, 1, QSizePolicy::Fixed, QSizePolicy::Fixed);
    ui_bottom_bar->lab_blur->setVisible(bulrVisible);

    ui_bottom_bar->slider_mosaic->setVisible(mosaicVisible);
    int mosaicSpace = mosaicVisible ? 10 : 0;
    ui_bottom_bar->space_mosaic->changeSize(mosaicSpace, 1, QSizePolicy::Fixed, QSizePolicy::Fixed);
    ui_bottom_bar->lab_mosaic->setVisible(mosaicVisible);
}

void ToolBar::onTopBtn()
{
    QToolButton* btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;

    qDebug() << "----@--->" << btn;

    PaintType type = static_cast<PaintType>(btn->property("type").toInt());
    emit sigTopBar(TopBarData(type, btn));   // Fix: 要先比 switchBottomDlg 里面先发射
    if (btn->isCheckable()) {
        paintBtnsExclusive(ui->topDlg, ":/images/top_bar/", btn, true);

        const bool& topHasChecked = dectTopBtnHasChecked();
        if (topHasChecked) switchBottomDlg(type, true);
        ui->bottomDlg->setVisible(topHasChecked);
    }

    adjustSize();
    // qDebug() << "---@1-->btn:" << btn << btn->objectName() << "isCheckable:" << btn->isCheckable() << "isChecked:" << btn->isChecked();
}



void ToolBar::onBottomBtn(int id, bool checked)
{
    GroupDlg* dlg = qobject_cast<GroupDlg*>(sender());
    // ColorPicker* colorDlg = qobject_cast<ColorPicker*>(sender());
    // qDebug() << "---@2-->dlg:" << dlg << "colorDlg:" << colorDlg << "id:" << id << "checked:" << checked;

    if (dlg) {
        PaintType type = static_cast<PaintType>(dlg->property("type").toInt());

        if (type == PaintType::PT_text) {

            m_da.type = PaintType::PT_text;
            m_da.textStyles.setFlag(TextStyle::TextStyleBold, ui_bottom_bar->tb_bold->isChecked());
            m_da.textStyles.setFlag(TextStyle::TextStyleItalic, ui_bottom_bar->tb_italic->isChecked());
            m_da.textStyles.setFlag(TextStyle::TextStyleOutline, ui_bottom_bar->tb_outline->isChecked());
            m_da.textStyles.setFlag(TextStyle::TextStyleUnderline, ui_bottom_bar->tb_underline->isChecked());
            m_da.textStyles.setFlag(TextStyle::TextStyleStrikeout, ui_bottom_bar->tb_strikeout->isChecked());
            emit sigBottomBarOther(m_da);

            qDebug() << "---@2-->dlg:" << dlg << "id:" << id << "checked:" << checked;

        } else {

            emit sigBottomBar(BottomBarData(type, id, checked, dlg, nullptr));
            setFuzzlySliderVisible(type, id);
        }

    // } else if (colorDlg) {
        // emit sigBottomBar(BottomBarData(PaintType::PT_max, -1, true, nullptr, colorDlg)); // 实际上只使用了最后一个参数 colorDlg
    }
}

void ToolBar::onAutoDisableUndoAndRedo(const bool &undoDisable, const bool &redoDisable)
{
    ui_top_bar->tbUndo->setDisabled(undoDisable);
    ui_top_bar->tbRedo->setDisabled(redoDisable);
}

void ToolBar::onBottomBarUIChanged(const BottomBarOtherData &da)
{
    if (da.type == PaintType::PT_fluzzy) {
        ui_bottom_bar->slider_blur->setValue(da.fuzzyBlur);
        ui_bottom_bar->slider_mosaic->setValue(da.fuzzyMosaic);
        ui_bottom_bar->lab_blur->setText(QString::number(da.fuzzyBlur));
        ui_bottom_bar->lab_mosaic->setText(QString::number(da.fuzzyMosaic));
    }
}

void ToolBar::onFontPtChanged(int pt)
{
    m_da.fontPt = pt;
    ui_bottom_bar->cbb_font_size->setCurrentText(QString::number(pt));
}

void ToolBar::onSliderFuzzy(int value)
{
    QSlider* slider = qobject_cast<QSlider*>(sender());
    if (!slider) return;

    const QString& num = QString::number(value);
    if (slider == ui_bottom_bar->slider_blur) ui_bottom_bar->lab_blur->setText(num);
    else if (slider == ui_bottom_bar->slider_mosaic) ui_bottom_bar->lab_mosaic->setText(num);

    int fuzzyBlur = ui_bottom_bar->slider_blur->value();
    int fuzzyMosaic  = ui_bottom_bar->slider_mosaic->value();

    m_da.type = PaintType::PT_fluzzy;
    m_da.id = -1;
    m_da.fuzzyBlur = fuzzyBlur;
    m_da.fuzzyMosaic = fuzzyMosaic;
    emit sigBottomBarOther(m_da);
}

void ToolBar::onFontFamily(const QFont &f)
{
    qDebug() << "---->" << sender() << "f:" << f;
    m_da.type = PaintType::PT_text;
    m_da.font.setFamily(f.family());
    emit sigBottomBarOther(m_da);
}

void ToolBar::onFontSize(const QString &val)
{
    m_da.type = PaintType::PT_text;
    m_da.fontPt = val.toInt();
    emit sigBottomBarOther(m_da);
}

void ToolBar::onPickedColor(const QColor &color)
{
    PaintType type = PaintType::PT_max;
    for (const auto& it : childrenTopBtn()) {
        if (it->isCheckable() && it->isChecked()) {
            int val = it->property("type").toInt();
            type = static_cast<PaintType>(val);
            break;
        }
    }

    emit sigBottomBar(BottomBarData(type, -1, true, nullptr, ui_bottom_bar->colorPickerDlg));
}

void ToolBar::enterEvent(QEvent *e)
{
    setCursor(Qt::ArrowCursor);
    // Capture* widget = qobject_cast<Capture*>(parent());
    // if (widget) {
    //     if (widget->actionType() == ActionType::AT_drawing_shap_without_text || widget->actionType() == ActionType::AT_drawing_only_text) {
    //         CJ.m_cd.isShowCollimatorCursor = false;
    //     }
    // }
    // emit sigScreenshotUpdate();
    QWidget::enterEvent(e);
}

void ToolBar::leaveEvent(QEvent *e)
{
    // Capture* widget = qobject_cast<Capture*>(parent());
    // if (widget) {
    //     if (widget->actionType() == ActionType::AT_drawing_shap_without_text) {
    //         CJ.m_cd.isShowCollimatorCursor = true;
    //     } else if (widget->actionType() == ActionType::AT_drawing_only_text) {
    //         CJ.m_cd.isShowCollimatorCursor = false;
    //     }
    // }
    // emit sigScreenshotUpdate();
    QWidget::leaveEvent(e);
}

void ToolBar::setDa(const BottomBarOtherData &newDa)
{
    m_da = newDa;
}

void ToolBar::setPenWidthPoint(int id)
{
    auto& w = ui_bottom_bar->grp_point;
    qDebug() << "w:" << w << "id:" << id; // << w->children();

    // QString name = "";
    // ui_bottom_bar->tb_point_small->setChecked(false);
    // ui_bottom_bar->tb_point_medium->setChecked(false);
    // ui_bottom_bar->tb_point_large->setChecked(false);

    // if (id == 0) ui_bottom_bar->tb_point_small->setChecked(true); //name = "tb_point_small";
    // else if (id == 1) ui_bottom_bar->tb_point_medium->setChecked(true); //name = "tb_point_medium";
    // else if (id == 2) ui_bottom_bar->tb_point_large->setChecked(true); //name = "tb_point_large";

    // ui_bottom_bar->tb_point_medium->setChecked(true);

    // const int idt = deteBottomBtnChecked(PaintType::PT_point);
    // emit sigBottomBar(BottomBarData(PaintType::PT_point, id, true, ui_bottom_bar->grp_point, nullptr)); // 实际只有 id 被使用到了


    // ui_bottom_bar->grp_point->update();
    // emit w->idToggled(id, true);
    // update();
    // XToolButton* btn = w->findChild<XToolButton*>(name);
    // if (btn) {
    //     qDebug() << "btn:" << btn;
    //     btn->setChecked(true);
    //     w->update();
    //     update();
    // }
}

BottomBarOtherData ToolBar::da() const
{
    return m_da;
}




