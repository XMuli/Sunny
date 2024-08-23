#include "toolbar.h"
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
#include "../helper/paintbarhelper.h"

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
    const double& scal = dpiScale(qGuiApp->screenAt(QCursor::pos()));
    const QSize size(ICON_SIZE * scal, ICON_SIZE * scal);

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
            qDebug() << "topDlg tb:" << tb << "type:" << type;
            tb->setProperty("type", type++);
            connect(tb, &QToolButton::clicked, this, &ToolBar::onTopBtn);
        }
    }

    for (auto& line : findChildren<QFrame*>()) {
        if (line == ui->verFrame) continue;
        else line->setFixedHeight(ICON_SIZE - 2 * ICON_PADDING);
    }

    ui_bottom_bar->grp_rectangle->setExclusive();
    ui_bottom_bar->grp_ellipse->setExclusive();
    ui_bottom_bar->grp_arrow->setExclusive();
    ui_bottom_bar->grp_marken_pen->setExclusive();
    ui_bottom_bar->grp_mosaic->setExclusive();
    ui_bottom_bar->grp_text->onlyTextEditDlg();
    ui_bottom_bar->grp_serial->setExclusive();
    ui_bottom_bar->grp_point->setExclusive();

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

bool ToolBar::topBtnHasChecked()
{
    for (const auto& it : childrenTopBtn()) {
        if (it->isCheckable() && it->isChecked())
            return true;
    }

    return false;
}

void ToolBar::switchBottomDlg(const PaintType type, const bool colorPickVisible)
{
    for (auto& it : childrenBottomDlg()) it->hide();
    ui_bottom_bar->grp_point->show();
    ui_bottom_bar->colorPickerDlg->setVisible(colorPickVisible);

    if (type == PaintType::PT_rectangle) {
        ui_bottom_bar->grp_rectangle->show();
    } else if (type == PaintType::PT_ellipse) {
        ui_bottom_bar->grp_ellipse->show();
    } else if (type == PaintType::PT_arrow) {
        ui_bottom_bar->grp_arrow->show();
    } else if (type == PaintType::PT_pencil) {

    } else if (type == PaintType::PT_marker_pen) {
        ui_bottom_bar->grp_marken_pen->show();
    } else if (type == PaintType::PT_mosaic) {
        ui_bottom_bar->grp_mosaic->show();
        ui_bottom_bar->grp_point->hide();
    } else if (type == PaintType::PT_text) {
        ui_bottom_bar->grp_text->show();
        ui_bottom_bar->grp_point->hide();
    } else if (type == PaintType::PT_serial) {
        ui_bottom_bar->grp_serial->show();
        ui_bottom_bar->grp_point->hide();
    } else if (type == PaintType::PT_point) {
    } else if (type == PaintType::PT_img_translate) {
    } else if (type == PaintType::PT_rolling_capture) {
    } else if (type == PaintType::PT_extract_text) {
    } else {
    }
}


void ToolBar::onTopBtn()
{
    QToolButton* btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;

    if (btn->isCheckable())
        paintBtnsExclusive(ui->topDlg, ":/images/top_bar/", btn, true);

    PaintType type = static_cast<PaintType>(btn->property("type").toInt());

    const bool& topBtnChecked = topBtnHasChecked();
    ui->bottomDlg->setVisible(topBtnChecked);
    if (topBtnChecked) switchBottomDlg(type, true);
    adjustSize();
    qDebug() << "------------->onBtnReleased:" << btn << btn->objectName() << "isCheckable:" << btn->isCheckable() << "isChecked:" << btn->isChecked();
}

void ToolBar::onButtonBtn()
{

}
