#include "settingnavui.h"
#include "ui/setting/ui_settingnavui.h"
#include "ui/setting/ui_settingui.h"
#include "ui_settingui.h"
#include "./sub_page/ui_sub_general.h"
#include "./sub_page/ui_sub_image_recognition.h"
#include "./sub_page/ui_sub_interface.h"
#include "./sub_page/ui_sub_output.h"
#include "./sub_page/ui_sub_shortcut.h"
#include "./sub_page/ui_sub_update.h"
#include "./sub_page/ui_sub_about.h"
#include "./sub_recognition/ui_sub_extract_text.h"
#include "./sub_recognition/ui_sub_image_translate.h"
#include <QDir>
#include <QUrl>
#include <QFontDialog>
#include <QSettings>
#include <QVBoxLayout>
#include <QPointer>
#include <QDateTime>
#include <QMessageBox>
#include <QMetaEnum>
#include <qtimer.h>
#include <QProcess>
#include <QFileDialog>
#include <QDesktopServices>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include "licenseui.h"
#include "communication.h"
#include "configjson.h"
#include "../capture/helper/paintbarhelper.h"
#include "../../process/ocr/online_ocr/helper/helper.h"

SettingNavUI::SettingNavUI(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SettingNavUI)
    , ui_sub_general(new Ui::SubGeneral)
    , ui_sub_interface(new Ui::SubInterface)
    , ui_sub_image_recognition(new Ui::SubImageRecognition)
    , ui_sub_output(new Ui::SubOutput)
    , ui_sub_shortcut(new Ui::SubShortcut)
    , ui_sub_update(new Ui::SubUpdate)
    , ui_sub_about(new Ui::SubAbout)
    , ui_sub_extract_text(new Ui::SubExtractText)
    , ui_sub_image_translate(new Ui::SubImageTranslate)
{
    ui->setupUi(this);
    initUI();
}

SettingNavUI::~SettingNavUI()
{
    delete ui;
    delete ui_sub_general;
    delete ui_sub_interface;
    delete ui_sub_image_recognition;
    delete ui_sub_output;
    delete ui_sub_shortcut;
    delete ui_sub_update;
    delete ui_sub_about;

    delete ui_sub_extract_text;
    delete ui_sub_image_translate;
}

void SettingNavUI::initUI()
{
    // 单独的 .ui 添加到 TabWidget 子对象中
    ui_sub_general->setupUi(ui->generalDlg);
    ui_sub_update->setupUi(ui->updateDlg);
    ui_sub_about->setupUi(ui->aboutDlg);

    auto& tree = ui->treeWidget;
    auto& stacked = ui->stackedWidget;
    QTreeWidgetItem* itemGeneral = new QTreeWidgetItem(tree, QStringList(tr("General")));
    QTreeWidgetItem* itemInterface = new QTreeWidgetItem(tree, QStringList(tr("Interface")));
    QTreeWidgetItem* itemOCR = new QTreeWidgetItem(tree, QStringList(tr("OCR")));
    QTreeWidgetItem* itemExtractText = new QTreeWidgetItem(itemOCR, QStringList(tr("Extract text")));
    QTreeWidgetItem* itemImageTrans = new QTreeWidgetItem(itemOCR, QStringList(tr("Image translation")));
    QTreeWidgetItem* itemOutput = new QTreeWidgetItem(tree, QStringList(tr("Output")));
    QTreeWidgetItem* itemShortcuts = new QTreeWidgetItem(tree, QStringList(tr("Shortcuts")));
    QTreeWidgetItem* itemInfo = new QTreeWidgetItem(tree, QStringList(tr("Info")));
    QTreeWidgetItem* itemUpdates = new QTreeWidgetItem(itemInfo, QStringList(tr("Updates")));
    QTreeWidgetItem* itemAbout = new QTreeWidgetItem(itemInfo, QStringList(tr("About")));

    tree->expandAll();

    QMap<QTreeWidgetItem*, int> itemToPageMap;
    itemToPageMap[itemGeneral] = stacked->indexOf(ui->generalDlg); //stacked->addWidget(ui->generalDlg);
    itemToPageMap[itemUpdates] = stacked->indexOf(ui->updateDlg);
    itemToPageMap[itemAbout] = stacked->indexOf(ui->aboutDlg);

    // 遍历并打印 QMap 的内容
    for (auto it = itemToPageMap.begin(); it != itemToPageMap.end(); ++it) {
        QTreeWidgetItem* item = it.key();
        int pageIndex = it.value();

        // 打印指针地址和页面索引
        qDebug() << "QTreeWidgetItem*" << item << "Page Index:" << pageIndex << "Item Text:" << item->text(0);
    }

    // 关联信号和槽，切换页面
    QObject::connect(ui->treeWidget, &QTreeWidget::currentItemChanged, [&, itemToPageMap](QTreeWidgetItem *current, QTreeWidgetItem *previous) {
        qDebug() << "current:" << current << itemToPageMap[current];
        if (current && itemToPageMap.contains(current)) {
            ui->stackedWidget->setCurrentIndex(itemToPageMap[current]);
        }
    });
}
