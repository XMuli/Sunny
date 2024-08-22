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

    // QTimer::singleShot(10, this, [this](){ ui_bottom_bar->tb_rectangle->setChecked(true); }); // fix: 点击 text 时， 时间太短 pickColor 控件还没有 adjustSize() 调整好

}

ToolBar::~ToolBar()
{
    delete ui;
    delete ui_top_bar;
    delete ui_bottom_bar;
}


#define ICON_SIZE 32          // 32 48   在 100% 缩放上 32px 比较合适，然后实际大小乘以主屏幕的屏幕缩放比
#define ICON_PADDING 4        //  4,  ICON_SIZE /4 更好看;  对应 absbtnsctrl.h 里还有一份

void ToolBar::initUI()
{
    const QString szIconBtnCSS = QString("border-style:none; padding: %1px").arg(ICON_PADDING);
    const double& scal = dpiScale(qGuiApp->screenAt(QCursor::pos()));
    const QSize size(ICON_SIZE * scal, ICON_SIZE * scal);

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
            qDebug() << "tb:" << tb;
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
    ui_bottom_bar->grp_rectangle->setExclusive();
    ui_bottom_bar->grp_text->onlyTextEditDlg();
    ui_bottom_bar->grp_serial->setExclusive();
    ui_bottom_bar->grp_point->setExclusive();


    adjustSize();
}


void ToolBar::onTopBtn()
{
    QToolButton* btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;

    if (btn->isCheckable())
        paintBtnsExclusive(ui->topDlg, ":/images/top_bar/", btn, true);

    adjustSize();
    qDebug() << "------------->onBtnReleased:" << btn << btn->objectName() << "isCheckable:" << btn->isCheckable() << "isChecked:" << btn->isChecked();
}
