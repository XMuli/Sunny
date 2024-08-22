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

    // ui_bottom_bar->colorPickerDlg->set

    adjustSize();
}

// bSpik: true-btn需要跳过统一逻辑，单独执行自己的逻辑修改 icon, false-全部都设置为回复默认; ret: true-有按钮处理选中按下  false-全部都没有按下
// 通过自定义 paintBtns-Exclusive 规则，改变自生 icon 的颜色
void ToolBar::paintBtnsExclusive(const QToolButton *btn, const bool &bSpik)
{
    QList<XToolButton*> childButtons = this->findChildren<XToolButton*>();  //
    for (auto& tb : childButtons) {

        // 仅传入进来的 btn 状态相反变化，而其余的都需要置为未选中状态
        if (tb->isCheckable()) {
            const QString path = ":/images/top_bar/" + tb->text();
            const QIcon origIcon(path);
            const QIcon newIcon(changedSVGColor(path, highlightColor(), tb->iconSize()));

            if (bSpik && btn && btn == tb) {
                tb->setIcon(tb->isChecked() ? newIcon : origIcon);
            } else {
                tb->setChecked(false);
                tb->setIcon(QIcon(origIcon));
            }
        }
    }
}

void ToolBar::onTopBtn()
{
    QToolButton* btn = qobject_cast<QToolButton*>(sender());
    if (!btn) return;

    if (btn->isCheckable()) {
        paintBtnsExclusive(btn, true);
    }

    adjustSize();
    qDebug() << "------------->onBtnReleased:" << btn << btn->objectName() << "isCheckable:" << btn->isCheckable() << "isChecked:" << btn->isChecked();
}
