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
#include "xtoolbutton.h"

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
    }

    for (auto& line : findChildren<QFrame*>()) {
        if (line == ui->verFrame) continue;
        else line->setFixedHeight(ICON_SIZE - 2 * ICON_PADDING);
    }

    // ui_bottom_bar->colorPickerDlg->set

    adjustSize();
}

// 默认返回主屏幕的缩放比
double dpiScale(const QScreen *scrn)
{
    double scal = scrn ? scrn->logicalDotsPerInch() / double(96) : 1;
    // qDebug() << "scrn:" << scrn << "DPIScale:" << scal;
    return scal;
}
