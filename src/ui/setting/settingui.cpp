#include "settingui.h"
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

// #define STR_ACCOUNT(_cloud, _account_type) QString("recognition.extract_text.account.%1.%2").arg(_cloud).arg(_account_type)
#define STR_EXTRACT_TEXT_ACCOUNT(_cloud, _account_type) "recognition.extract_text.account." _cloud "." _account_type


SettingUI::SettingUI(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SettingUI)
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

SettingUI::~SettingUI()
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

void SettingUI::initUI()
{
    setWindowFlags(windowFlags() & ~Qt::WindowMinMaxButtonsHint);

    this->setAttribute(Qt::WA_PaintOnScreen, false);  // 因为它会直接绘制到屏幕上，而不是使用双缓冲机制，可能导致绘制不平滑。
    // this->setAttribute(Qt::WA_OpaquePaintEvent, false);
    // this->setAttribute(Qt::WA_NoSystemBackground, false);

    // 单独的 .ui 添加到 TabWidget 子对象中
    ui_sub_general->setupUi(ui->generalDlg);
    ui_sub_interface->setupUi(ui->interfaceDlg);
    ui_sub_image_recognition->setupUi(ui->imageRecognitionDlg);
    ui_sub_output->setupUi(ui->outputDlg);
    ui_sub_shortcut->setupUi(ui->shortcutDlg);
    ui_sub_update->setupUi(ui->updateDlg);
    ui_sub_about->setupUi(ui->aboutDlg);

    ui_sub_extract_text->setupUi(ui_sub_image_recognition->extractTextDlg);
    ui_sub_image_translate->setupUi(ui_sub_image_recognition->imgTransDlg);
    // setFixedWidth(760);
    // const auto scrn = qGuiApp->screenAt(QCursor::pos());
    // const double scal = scrn ? dpiScale(scrn) : 1;
    setMinimumWidth(800);
    // setMinimumHeight(400);

    initSubGeneralUI();
    initSubInterfaceUI();
    initSubimageRecognitionUI();
    initSubOutputUI();
    initSubShotrcutUI();
    initSubUpdateUI();
    initSubAboutUI();

    initSubExtractTextUI();
    initSubImageTranslateUI();

    // ui->tabWidget->tabBar()->setTabVisible(2, false);  // 仅隐藏标签页
    ui_sub_shortcut->resetDlg->hide();

    on_tabWidget_currentChanged(0);
    connect(&COMM, &Communication::sigLanguageChange, this, [this]() { ui->retranslateUi(this);});
}

void SettingUI::initSubGeneralUI()
{
    const auto& currLanguage = CJ_GET_QSTR("general.language");
    const auto& languages = languageMap();
    for (const auto& it : languages) ui_sub_general->cbbLanguage->addItem(it.first, it.second);
    ui_sub_general->cbbLanguage->setCurrentText(currLanguage);
    ui_sub_general->btnFont->setText(CJ_GET_QSTR("general.font"));
    ui_sub_general->cbAutostart->setChecked(CJ_GET("general.autostart").get<bool>());
    ui_sub_general->btnFont->resize(ui_sub_general->cbbLanguage->size());

#if defined(Q_OS_MACOS)
    ui_sub_general->cbAutostart->hide();
#endif
    // sub_general.ui
    onLanguageChanged("");
    connect(ui_sub_general->cbbLanguage, &QComboBox::currentTextChanged, this, &SettingUI::onLanguageChanged);
    connect(ui_sub_general->btnFont, &QPushButton::released, this, &SettingUI::onFontChanged);
    connect(ui_sub_general->cbAutostart, &QCheckBox::clicked, this, &SettingUI::onAutostart);
}

void SettingUI::initSubInterfaceUI()
{
    auto& w = ui_sub_interface;
    // Display
    QStringList icons = {"auto", "logo", "logo_balck", "logo_white"};
    QStringList names = {tr("auto"), tr("colours"), tr("balck"), tr("white")};
    QString tray_icon = CJ_GET_QSTR("interface.display.tray_icon");
    int tray_icon_idx = 1;
    for (int i = 0; i < icons.count(); ++i) {
        if (tray_icon == icons.at(i)) tray_icon_idx = i;
        w->cbb_tray_icon->addItem(QIcon(":/logo/" + icons.at(i) + ".svg"), names.at(i), icons.at(i));
    }
    w->cbb_tray_icon->setCurrentIndex(tray_icon_idx);
    onTrayIconCurrentIndexChanged(tray_icon_idx);

    QString theme_color = CJ_GET_QSTR("interface.display.theme_color");
    w->horColorPicker->setColorPickerType(ColorPickerType::CT_horizontal);
    w->horColorPicker->setCurrPickedColor(theme_color);

    // 边框和十字线
    const auto& list =  createColorList();
    for (const ColorInfo &it :list) {  // 访问枚举值、颜色代码和翻译名称
        QIcon icon(":/images/setting/interface_widget/" + it.colorName + ".svg");
        w->cbb_border_color->addItem(icon, it.colorNameTranslation, it.colorCode);
        w->cbb_crosshair_color->addItem(icon, it.colorNameTranslation, it.colorCode);
    }
    const double height = w->cbb_border_color->height() * 3.0 / 4 - 2;
    const QSize size(height, height);
    w->cbb_border_color->setIconSize(size);

    QString border_color = CJ_GET_QSTR("interface.border_and_crosshair.border.color");
    QString crosshair_color = CJ_GET_QSTR("interface.border_and_crosshair.crosshair.color");
    w->cbb_crosshair_color->setIconSize(size);
    w->cbb_border_color->setCurrentIndex(findColorIndex(list, border_color));
    w->cbb_crosshair_color->setCurrentIndex(findColorIndex(list, crosshair_color));
    w->sb_border_color->setValue(CJ_GET("interface.border_and_crosshair.border.width").get<int>());
    w->sb_crosshair_color->setValue(CJ_GET("interface.border_and_crosshair.crosshair.width").get<int>());

    // Magnifier
    QStringList color_value = {"None",  "RGB", "HEX", "RGB + HEX", "HEX + RGB"};
    w->cbb_magnifier_color_value->addItems(color_value);
    w->cbb_magnifier_color_value->setCurrentText(CJ_GET_QSTR("interface.magnifier.color_value"));
    w->cb_no_sharp->setChecked(CJ_GET("interface.magnifier.no_sharp").get<bool>());
    w->cb_uppercase_hex->setChecked(CJ_GET("interface.magnifier.uppercase_hex").get<bool>());
    w->cb_show_usage_tips->setChecked(CJ_GET("interface.magnifier.show_usage_tips").get<bool>());

    // auto_detect_windows
    QButtonGroup *group = new QButtonGroup(w->gb_auto_detect_win);   // 将按钮添加到按钮组并设置 ID,互斥
    group->addButton(w->rb_classical, 0);
    group->addButton(w->tb_depth, 1);
    group->addButton(w->tb_disable, 2);
    group->button(CJ_GET("interface.auto_detect_windows.algorithm").get<int>())->setChecked(true);

    connect(w->cbb_tray_icon, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onTrayIconCurrentIndexChanged);
    connect(w->horColorPicker, &ColorPicker::sigPickedColor, this, &SettingUI::onThemeColorChanged);

    connect(w->cbb_border_color, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onBorderColor);
    connect(w->sb_border_color, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onBorderWidth);
    connect(w->cbb_crosshair_color, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCrosshairColor);
    connect(w->sb_crosshair_color, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onCrosshairWidth);
    connect(w->cb_show_crosshair, &QCheckBox::toggled, this, &SettingUI::onCrosshairVisable);

    connect(w->cbb_magnifier_color_value, QOverload<const QString &>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onMagnifierColorCalueChanged);
    connect(w->cb_no_sharp, &QCheckBox::toggled, this, &SettingUI::onNoSharp);
    connect(w->cb_uppercase_hex, &QCheckBox::toggled, this, &SettingUI::onUppercaseHex);
    connect(w->cb_show_usage_tips, &QCheckBox::toggled, this, &SettingUI::onShowUsageTips);

    connect(group, QOverload<int>::of(&QButtonGroup::buttonClicked), this, &SettingUI::onAutoDetectWindows);
}

void SettingUI::initSubimageRecognitionUI()
{

}

void SettingUI::initSubOutputUI()
{
    const auto& image_quality = CJ_GET("output.image_quality").get<int>();
    const auto& manual_save_file_name = CJ_GET_QSTR("output.manual_save.file_name");
    const auto& manual_save_remeber_last_image_extension = CJ_GET("output.manual_save.remeber_last_image_extension").get<bool>();

    const auto& quick_save_path = CJ_GET_QSTR("output.quick_save.path");
    const auto& quick_save_show_notification = CJ_GET("output.quick_save.show_notification").get<bool>();
    const auto& auto_save_disable = CJ_GET("output.auto_save.enable").get<bool>();
    const auto& auto_save_path = CJ_GET_QSTR("output.auto_save.path");

    auto& w = ui_sub_output;
    w->sb_image_quality->setValue(image_quality);
    w->le_manual_save_file_name->setText(manual_save_file_name);
    const auto& manual_save_file_name_real= formatToFileName(manual_save_file_name);
    w->lab_manual_save_file_name_preview->setText(manual_save_file_name_real);
    w->lab_manual_save_file_name_preview->setToolTip(manual_save_file_name_real);
    w->cb_remeber_last_image_extension->setChecked(manual_save_remeber_last_image_extension);

    w->le_quick_save_path->setText(quick_save_path);
    const auto& quick_save_path_real= formatToFileName(quick_save_path);
    w->lab_quick_save_path_preview->setText(formatToFileName(quick_save_path_real));
    w->lab_quick_save_path_preview->setToolTip(formatToFileName(quick_save_path_real));
    w->cb_quick_save_show_notification->setChecked(quick_save_show_notification);
    w->gb_auto_save->setChecked(auto_save_disable);
    w->le_auto_save_path->setText(auto_save_path);
    const auto& auto_save_path_real= formatToFileName(auto_save_path);
    w->lab_auto_save_path_preview->setText(auto_save_path_real);
    w->lab_auto_save_path_preview->setToolTip(auto_save_path_real);

    connect(w->sb_image_quality, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onImageQualityValueChanged);
    connect(w->le_manual_save_file_name, &QLineEdit::textChanged, this, &SettingUI::onLineEditManualSaveFileName);
    connect(w->cb_remeber_last_image_extension, &QCheckBox::toggled, this, &SettingUI::onRemeberLastImageExtension);

    connect(w->le_quick_save_path, &QLineEdit::textChanged, this, &SettingUI::onLineEditQuickSavePath);
    connect(w->cb_quick_save_show_notification, &QCheckBox::toggled, this, &SettingUI::onQuickSaveShowNotification);
    connect(w->tb_quick_save_open_folder, &QToolButton::released, this, &SettingUI::onQuickSaveOpenFolder);
    connect(w->tb_quick_save_change_folder, &QToolButton::released, this, &SettingUI::onQuickSaveChangeFolder);

    connect(w->le_auto_save_path, &QLineEdit::textChanged, this, &SettingUI::onLineEditAutoSavePath);
    connect(w->gb_auto_save, &QGroupBox::toggled, this, &SettingUI::onAutoSaveSetDiasble);
    connect(w->tb_auto_save_open_folder, &QToolButton::released, this, &SettingUI::onAutoSaveOpenFolder);
    connect(w->tb_auto_save_change_folder, &QToolButton::released, this, &SettingUI::onAutoSaveChangeFolder);
}

void SettingUI::initSubShotrcutUI()
{
    CJ_GET("shortcuts.disable").get<bool>();
    const auto& capture = CJ_GET_QSTR("shortcuts.capture");
    const auto& delay_capture = CJ_GET_QSTR("shortcuts.delay_capture");
    const auto& scroll_capture = CJ_GET_QSTR("shortcuts.scroll_capture");
    const auto& image_translate_capture = CJ_GET_QSTR("shortcuts.image_translate_capture");
    const auto& extract_text_capture = CJ_GET_QSTR("shortcuts.extract_text_capture");
    const auto& open_extract_text = CJ_GET_QSTR("shortcuts.open_extract_text");

    auto& w = ui_sub_shortcut;
    w->hte_cpature->setText(capture);
    w->hte_delay_capture->setText(delay_capture);
    w->hte_scroll_capture->setText(scroll_capture);
    w->hte_image_i18n_capture->setText(image_translate_capture);
    w->hte_extract_text_capture->setText(extract_text_capture);
    w->hte_open_extract_text->setText(open_extract_text);

    setHotkeyIconStatus(w->lab_cpature, HotKeyType::HKT_capture);
    setHotkeyIconStatus(w->lab_delay_capture, HotKeyType::HKT_delay_capture);
    setHotkeyIconStatus(w->lab_scroll_capture, HotKeyType::HKT_scroll_capture);
    setHotkeyIconStatus(w->lab_image_i18n_capture, HotKeyType::HKT_image_translate_capture);
    setHotkeyIconStatus(w->lab_extract_text_capture, HotKeyType::HKT_extract_text_capture);
    setHotkeyIconStatus(w->lab_open_extract_text, HotKeyType::HKT_open_extract_text);

    w->hte_delay_capture->setEnabled(false);
    w->hte_scroll_capture->setEnabled(false);
    // w->hte_extract_text_capture->setEnabled(false);

    for (auto& it : ui->shortcutDlg->findChildren<ShortcutLineEdit*>()) {
        qDebug() << "it:" << it;
        connect(it, &ShortcutLineEdit::sigKeySequenceChanged, this, &SettingUI::onKeySeqChanged);
    }
}

void SettingUI::initSubUpdateUI()
{
    // ui_sub_update
    const auto& enable_auto_check = CJ_GET("update.enable_auto_check").get<bool>();
    const auto& join_inside = CJ_GET("update.join_inside").get<bool>();
    const auto& day = CJ_GET("update.day").get<int>();
    ui_sub_update->cbAutoCheckUpdate->setChecked(enable_auto_check);
    ui_sub_update->cbJoinInsiderProgram->setChecked(join_inside);
    ui_sub_update->sbDay->setValue(day);
    setCheckUpdateStatus();

    const auto& proxyType = CJ_GET("update.porxy.type").get<int>();
    const auto& server = CJ_GET_QSTR("update.porxy.server");
    const auto& port = CJ_GET("update.porxy.port").get<int>();
    const auto& url_down = CJ_GET_QSTR("update.porxy.url_down");

    ui_sub_update->cbbProxyType->addItem(tr("No Proxy"), QVariant::fromValue(VersionUpdater::NoProxy));
    ui_sub_update->cbbProxyType->addItem(tr("System Proxy"), QVariant::fromValue(VersionUpdater::SystemProxy));
    ui_sub_update->cbbProxyType->addItem("HTTP", QVariant::fromValue(VersionUpdater::HttpProxy));
    ui_sub_update->cbbProxyType->addItem("SOCKS5", QVariant::fromValue(VersionUpdater::Socks5Proxy));
    ui_sub_update->cbbProxyType->setCurrentIndex(proxyType);
    ui_sub_update->leIP->setText(server);
    ui_sub_update->sbPort->setValue(port);
    setServerIPStatus();
    // 设置进度条的样式表
    ui_sub_update->progressBar->setStyleSheet(
        "QProgressBar#progressBar {"
        "    border: none;"
        "    background: rgb(54, 54, 54);"
        "    border-radius: 6px;"
        "    text-align: center;"
        "    color: rgb(229, 229, 229);"
        "}"
        "QProgressBar::chunk {"
        "    background-color: rgb(58, 154, 255);"
        "    border-radius: 4px;"
        "}"
        );
    ui_sub_update->downProgessDlg->hide();
    ui_sub_update->btnTest->hide();

    // sub_update.ui
    connect(ui_sub_update->cbAutoCheckUpdate, &QCheckBox::clicked, this, &SettingUI::onAutoCheckUpdateClicked);
    connect(ui_sub_update->sbDay, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onDayValueChanged);
    connect(ui_sub_update->cbJoinInsiderProgram, &QCheckBox::clicked, this, &SettingUI::onJoinInsiderProgramToggled);

    connect(ui_sub_update->cbbProxyType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::setServerIPStatus);
    connect(ui_sub_update->cbbProxyType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onSetProxy);
    connect(ui_sub_update->leIP, &QLineEdit::editingFinished, this, &SettingUI::onSetProxy);
    connect(ui_sub_update->sbPort, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onSetProxy);
    connect(ui_sub_update->btnTest, &QPushButton::released, this, &SettingUI::onTestReleased);
    connect(ui_sub_update->tbDownUrl, &QToolButton::released, this, &SettingUI::onDownUrlReleased);
    connect(ui_sub_update->btnCheckUpdate, &QPushButton::released, this, &SettingUI::onCheckUpdateReleased);
}


void SettingUI::initSubAboutUI()
{
    QString htmlContent = R"(
    <b>Support</b>
    <hr>
    <table>
        <tr>
            <td>Home Page</td>
            <td>&nbsp;-&nbsp;</td>
            <td><a href='https://sunny.xmuli.tech/' style='color: #57a73f;'>https://sunny.xmuli.tech</a></td>
        </tr>
        <tr>
            <td>Feedback</td>
            <td>&nbsp;-&nbsp;</td>
            <td><a href='https://github.com/XMuli/SunnyPages/issues' style='color: #57a73f;'>github-issues</a></td>
        </tr>
    </table>
    <br><hr>
    <b>Translators +</b>
    <table>
        <tr>
            <td>Portuguese-Brazilian</td>
            <td>&nbsp;-&nbsp;</td>
            <td><a href='https://github.com/thiagodalsoto' style='color: #57a73f;'>Thiago Dalsoto</a></td>
        </tr>
        <tr>
            <td>German</td>
            <td>&nbsp;-&nbsp;</td>
            <td><a href='https://github.com/tomsphotoart' style='color: #57a73f;'>Toms Photoart</a></td>
        </tr>
        <!-- Add more translators as needed -->
    </table>
    <br><hr>
    <b>UI</b>
    <p>0xHugoC</p>
)";

    QTextEdit *textBrowser = ui_sub_about->textBrowser;
    textBrowser->insertHtml(htmlContent);

    connect(ui_sub_about->btnLicenses, &QPushButton::released, this, &SettingUI::onLicensesRelease);
    connect(COMM.verUpdate(), &VersionUpdater::sigDownloadProgress, this, &SettingUI::onDownloadProgress);
}

void SettingUI::hideAllTabWidget()
{
    // for (int i = 0; i < ui->tabWidget->count(); ++i) {
    //     ui->tabWidget->setTabVisible(i, false);
    // }

    ui->generalDlg->hide();
    ui->interfaceDlg->hide();
    ui->imageRecognitionDlg->hide();
    ui->outputDlg->hide();
    ui->shortcutDlg->hide();
    ui->updateDlg->hide();
    ui->aboutDlg->hide();
}

void SettingUI::updateI18nAllQCombobox()
{
    auto& w_cbb = ui_sub_extract_text->cbbExtractText;
    w_cbb->clear();
    const auto list = ListExtractText();
    for (const auto& it : list) {
        QIcon icon(QString(":/images/image_recognition/%1.svg").arg(it.first));
        w_cbb->addItem(icon, it.second, it.first);
    }

    w_cbb->setCurrentText(findKeyByValue(list, CJ_GET_QSTR("recognition.extract_text.use_engine")));
    // onCbExtractTextCurrentIndexChanged(w_cbb->currentIndex());

}

void SettingUI::initSubExtractTextUI()
{
    auto& w = ui_sub_extract_text;
    auto& w_cbb = w->cbbExtractText;
    const auto list = ListExtractText();
    for (const auto& it : list) {
        QIcon icon(QString(":/images/image_recognition/%1.svg").arg(it.first));
        w_cbb->addItem(icon, it.second, it.first);
    }

    w_cbb->setCurrentText(findKeyByValue(list, CJ_GET_QSTR("recognition.extract_text.use_engine")));
    onCbExtractTextCurrentIndexChanged(w_cbb->currentIndex());
    onExtractTextTokenToggled(false);

    connect(w_cbb,   QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbExtractTextCurrentIndexChanged);
    connect(w->tbToken, &QToolButton::toggled, this, &SettingUI::onExtractTextTokenToggled);
    connect(w->leID, &QLineEdit::textChanged, this, &SettingUI::onExtractTextLeID);
    connect(w->leKey, &QLineEdit::textChanged, this, &SettingUI::onExtractTextLeKey);
}

void SettingUI::initSubImageTranslateUI()
{
    auto& w = ui_sub_image_translate;
    auto& w_cbb = w->cbbImgTrans;

    // 缓存 ListImageTranslate 和各个 transList 函数的结果
    const auto imageTranslateList = ListImageTranslate();
    const auto transTenentSourceList = transListTenent(true);
    const auto transTenentTargetList = transListTenent(false);
    const auto transBaiduSourceList = transListBaidu(true);
    const auto transBaiduTargetList = transListBaidu(false);
    const auto transYoudaoSourceList = transListYoudao(true);
    const auto transYoudaoTargetList = transListYoudao(false);

    // 添加 imageTranslate 项目到组合框
    for (const auto& it : imageTranslateList) {
        QIcon icon(QString(":/images/image_recognition/%1.svg").arg(it.first));
        w_cbb->addItem(icon, it.second, it.first);
    }

    // 添加 Tenent、Baidu、Youdao 的源语言和目标语言项
    for (const auto& it : transTenentSourceList) w->cbb_source_tenent->addItem(it.second, it.first);
    for (const auto& it : transTenentTargetList) w->cbb_target_tenent->addItem(it.second, it.first);
    for (const auto& it : transBaiduSourceList) w->cbb_source_baidu->addItem(it.second, it.first);
    for (const auto& it : transBaiduTargetList) w->cbb_target_baidu->addItem(it.second, it.first);
    for (const auto& it : transYoudaoSourceList) w->cbb_source_youdao->addItem(it.second, it.first);
    for (const auto& it : transYoudaoTargetList) w->cbb_target_youdao->addItem(it.second, it.first);

    // 设置当前选中的项
    w->cbb_source_tenent->setCurrentText(findKeyByValue(transTenentSourceList, CJ_GET_QSTR("recognition.image_translate.tencent_cloud.souce_language")));
    w->cbb_source_baidu->setCurrentText(findKeyByValue(transBaiduSourceList, CJ_GET_QSTR("recognition.image_translate.baidu_cloud.souce_language")));
    w->cbb_source_youdao->setCurrentText(findKeyByValue(transYoudaoSourceList, CJ_GET_QSTR("recognition.image_translate.youdao_cloud.souce_language")));

    w->cbb_target_tenent->setCurrentText(findKeyByValue(transTenentTargetList, CJ_GET_QSTR("recognition.image_translate.tencent_cloud.target_language")));
    w->cbb_target_baidu->setCurrentText(findKeyByValue(transBaiduTargetList, CJ_GET_QSTR("recognition.image_translate.baidu_cloud.target_language")));
    w->cbb_target_youdao->setCurrentText(findKeyByValue(transYoudaoTargetList, CJ_GET_QSTR("recognition.image_translate.youdao_cloud.target_language")));

    // 设置 imageTranslate 当前选中的项
    w_cbb->setCurrentText(findKeyByValue(imageTranslateList, CJ_GET_QSTR("recognition.image_translate.use_engine")));

    onCbImgTransCurrentIndexChanged(w_cbb->currentIndex());
    onImgTransTokenToggled(false);
    // 连接信号和槽
    connect(w_cbb, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbImgTransCurrentIndexChanged);

    connect(w->leID, &QLineEdit::textChanged, this, &SettingUI::onImgTransTextLeID);
    connect(w->leKey, &QLineEdit::textChanged, this, &SettingUI::onImgTransTextLeKey);
    connect(w->tbToken, &QToolButton::toggled, this, &SettingUI::onImgTransTokenToggled);
    connect(w->cbb_source_tenent, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransSourceTenent);
    connect(w->cbb_target_tenent, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransTargetTenent);
    connect(w->cbb_source_baidu, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransSourceBaidu);
    connect(w->cbb_target_baidu, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransTargetBaidu);
    connect(w->cbb_source_youdao, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransSourceYoudao);
    connect(w->cbb_target_youdao, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &SettingUI::onCbbImgTransTargetYoudao);
}


void SettingUI::updateSubOutputUI()
{
    // 控件之间互相实时预览，需要先断开连接，刷新界面即可
    auto& w = ui_sub_output;
    disconnect(w->sb_image_quality, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingUI::onImageQualityValueChanged);
    disconnect(w->le_manual_save_file_name, &QLineEdit::textChanged, this, &SettingUI::onLineEditManualSaveFileName);
    disconnect(w->cb_remeber_last_image_extension, &QCheckBox::toggled, this, &SettingUI::onRemeberLastImageExtension);

    disconnect(w->le_quick_save_path, &QLineEdit::textChanged, this, &SettingUI::onLineEditQuickSavePath);
    disconnect(w->cb_quick_save_show_notification, &QCheckBox::toggled, this, &SettingUI::onQuickSaveShowNotification);
    disconnect(w->tb_quick_save_open_folder, &QToolButton::released, this, &SettingUI::onQuickSaveOpenFolder);
    disconnect(w->tb_quick_save_change_folder, &QToolButton::released, this, &SettingUI::onQuickSaveChangeFolder);

    disconnect(w->le_auto_save_path, &QLineEdit::textChanged, this, &SettingUI::onLineEditAutoSavePath);
    disconnect(w->gb_auto_save, &QGroupBox::toggled, this, &SettingUI::onAutoSaveSetDiasble);
    disconnect(w->tb_auto_save_open_folder, &QToolButton::released, this, &SettingUI::onAutoSaveOpenFolder);
    disconnect(w->tb_auto_save_change_folder, &QToolButton::released, this, &SettingUI::onAutoSaveChangeFolder);

    initSubOutputUI();
}

void SettingUI::setHotkeyIconStatus(QLabel *lab, const HotKeyType &type)
{
    if (!lab) return;
    const QString& t = COMM.shortcutStatus(type) ? "correct" : "error";
    const QString& path = QString(":/images/setting/shortcut_widget/%1.svg").arg(t);
    lab->setPixmap(QPixmap(path));
}

void SettingUI::setCheckUpdateStatus()
{
    bool checked = ui_sub_update->cbAutoCheckUpdate->isChecked();
    ui_sub_update->cbJoinInsiderProgram->setDisabled(!checked);
    ui_sub_update->sbDay->setDisabled(!checked);
}

void SettingUI::closeEvent(QCloseEvent *e)
{
    ui_sub_update->labDown->setText("");
    ui_sub_update->progressBar->setValue(0);
    ui_sub_update->downProgessDlg->setVisible(false);
    CJ.onSyncToFile();
    QWidget::closeEvent(e);
}

void SettingUI::onLanguageChanged(const QString &arg1)
{
    COMM.loadTranslation(arg1);
    ui_sub_extract_text->retranslateUi(this);
    ui_sub_image_translate->retranslateUi(this);

    ui_sub_general->retranslateUi(this);
    ui_sub_interface->retranslateUi(this);
    ui_sub_image_recognition->retranslateUi(this);
    ui_sub_output->retranslateUi(this);
    ui_sub_shortcut->retranslateUi(this);
    ui_sub_update->retranslateUi(this);
    ui_sub_about->retranslateUi(this);
    ui->retranslateUi(this);  // fix: 在 uiSubXxx 后面，i18n 被刷新为 Form

    ui_sub_general->btnFont->setText(CJ_GET_QSTR("general.font")); // fix: 切换语言后会被刷新掉
    ui_sub_about->labProject->setText(QString("%1").arg(QString(XPROJECT_NAME).toUpper()));
    ui_sub_about->labBit->setText(tr("%1-bit").arg(XARCH_BIT));
    ui_sub_about->labVersion->setText(tr("Version %1 (%2) - %3 %4").arg(XPROJECT_VERSION).arg(XBUILD_TIME).arg(XCOMPILER).arg(XCOMPILER_ID));
    // updateI18nAllQCombobox();
    setWindowTitle(tr("%1 Setting").arg(XPROJECT_NAME));

    CJ_SET("general.language", arg1.toStdString());
}

void SettingUI::onFontChanged()
{
    bool ok = false;
    const auto fontFamily = ui_sub_general->btnFont->text();
    QFont font = QFontDialog::getFont(&ok, QFont(fontFamily.split(',').at(0)), this, tr("Select Font"));
    if (!ok) return;

    QString text = QString("%1,%2").arg(font.family()).arg(font.pointSize());
    COMM.setAppFont(text);
    ui_sub_general->btnFont->setText(text);

    CJ_SET("general.font", text.toStdString());
    qDebug("当前选择的字体是[%s]-是否加粗[%d]-是否倾斜[%d]-字号[%d]", font.family().toUtf8().data(), font.bold(), font.italic(), font.pointSize());
}

void SettingUI::onAutostart(bool checked)
{
#if defined(Q_OS_WIN)
    QSettings reg("HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    if (checked) {
        QString strAppPath = QDir::toNativeSeparators(qApp->applicationFilePath());
        strAppPath.replace(QChar('/'), QChar('\\'), Qt::CaseInsensitive);
        reg.setValue(XPROJECT_NAME, strAppPath);
    } else {
        reg.setValue(XPROJECT_NAME, "");
    }
#elif defined (Q_OS_LINUX)
    // *.desktop 复制到 "~/.config/autostart/" 目录下实现开机自启动
    const QString desktopDir = "/usr/share/applications/tech.xmuli.sunny.desktop";
    const QString targetDir = QDir::homePath() + "/.config/autostart/";
    const QString targetFile = targetDir + "tech.xmuli.sunny.desktop";

    if (checked) {
        QDir().mkpath(targetDir);    // 创建目标目录（如果不存在）
        if (QFile::copy(desktopDir, targetFile)) qDebug() << "File tech.xmuli.sunny.desktop copied successfully to" << targetFile;
        else qDebug() << "Failed to copy file";
    } else {
        if (QFile::remove(targetFile)) qDebug() << "File removed successfully from" << targetFile;
        else qDebug() << "Failed tech.xmuli.sunny.desktop to remove file";
    }
#else
#endif

    CJ_SET("general.autostart", checked);
}

void SettingUI::onTrayIconCurrentIndexChanged(int index)
{
    const QString& text = ui_sub_interface->cbb_tray_icon->currentData().toString();
    CJ_SET("interface.display.tray_icon", text.toStdString());
    emit COMM.sigTrayIconColorChange(text);
}

void SettingUI::onThemeColorChanged(const QColor &color)
{
    CJ_SET("interface.display.theme_color", color.name().toStdString());
}

void SettingUI::onBorderColor(int index)
{
    const QString& text = ui_sub_interface->cbb_border_color->currentData().toString();
    CJ_SET("interface.border_and_crosshair.border.color", text.toStdString());
}

void SettingUI::onBorderWidth(int arg1)
{
    CJ_SET("interface.border_and_crosshair.border.width", arg1);
}

void SettingUI::onCrosshairColor(int index)
{
    const QString& text = ui_sub_interface->cbb_crosshair_color->currentData().toString();
    CJ_SET("interface.border_and_crosshair.crosshair.color", text.toStdString());
}

void SettingUI::onCrosshairWidth(int arg1)
{
    CJ_SET("interface.border_and_crosshair.crosshair.width", arg1);
}

void SettingUI::onCrosshairVisable(bool checked)
{
    CJ_SET("interface.border_and_crosshair.crosshair.show", checked);
}

void SettingUI::onMagnifierColorCalueChanged(const QString &arg1)
{
    CJ_SET("interface.magnifier.color_value", arg1.toStdString());
}

void SettingUI::onNoSharp(bool checked)
{
    CJ_SET("interface.magnifier.no_sharp", checked);
}

void SettingUI::onUppercaseHex(bool checked)
{
    CJ_SET("interface.magnifier.uppercase_hex", checked);
}

void SettingUI::onShowUsageTips(bool checked)
{
    CJ_SET("interface.magnifier.show_usage_tips", checked);
}

void SettingUI::onAutoDetectWindows(int id)
{
    qDebug() << "Button with ID" << id << "was clicked";
    CJ_SET("interface.auto_detect_windows.algorithm", id);
}

void SettingUI::onCbExtractTextCurrentIndexChanged(int index)
{
    qDebug() << "index:" << index;
    auto& w = ui_sub_extract_text;
    auto& w_cbb = w->cbbExtractText;
    w->gbAccount->setTitle(w_cbb->currentText() + tr(" Account"));
    const QString data = w_cbb->currentData().toString();
    w->gbAccount->setDisabled(data == "offline_ocr");

    QString id = "";
    QString key = "";
    if (data == "tencent_cloud") {
        id = CJ_GET_QSTR(STR_EXTRACT_TEXT_ACCOUNT("tencent_cloud", "id"));
        key = CJ_GET_QSTR(STR_EXTRACT_TEXT_ACCOUNT("tencent_cloud", "key"));
    } else if (data == "baidu_cloud") {
        id = CJ_GET_QSTR(STR_EXTRACT_TEXT_ACCOUNT("baidu_cloud", "id"));
        key = CJ_GET_QSTR(STR_EXTRACT_TEXT_ACCOUNT("baidu_cloud", "key"));
    }

    w->leID->setText(CJ.decryptString(id.toStdString()));
    w->leKey->setText(CJ.decryptString(key.toStdString()));

    CJ_SET("recognition.extract_text.use_engine", data.toStdString());
}

void SettingUI::onCbImgTransCurrentIndexChanged(int index)
{
    qDebug() << "index:" << index;
    auto& w = ui_sub_image_translate;
    auto& w_cbb = w->cbbImgTrans;
    w->gbAccount->setTitle(w_cbb->currentText() + tr(" Account"));
    const QString data = w_cbb->currentData().toString();

    // 账号密码改变
    QString id = "";
    QString key = "";
    #define STR_IMG_TRANS_ACCOUNT(_cloud, _account_type) "recognition.image_translate." _cloud "." _account_type
    if (data == "tencent_cloud") {
        id = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("tencent_cloud", "id"));
        key = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("tencent_cloud", "key"));
    } else if (data == "baidu_cloud") {
        id = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("baidu_cloud", "id"));
        key = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("baidu_cloud", "key"));
    } else if (data == "youdao_cloud") {
        id = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("youdao_cloud", "id"));
        key = CJ_GET_QSTR(STR_IMG_TRANS_ACCOUNT("youdao_cloud", "key"));
    }

    w->leID->setText(CJ.decryptString(id.toStdString()));
    w->leKey->setText(CJ.decryptString(key.toStdString()));

    // 底部的语言切换
    w->stackedWidget->setCurrentIndex(index);
    // 缓存 ListImageTranslate 和各个 transList 函数的结果
    const auto imageTranslateList = ListImageTranslate();
    const auto transTenentSourceList = transListTenent(true);
    const auto transTenentTargetList = transListTenent(false);
    const auto transBaiduSourceList = transListBaidu(true);
    const auto transBaiduTargetList = transListBaidu(false);
    const auto transYoudaoSourceList = transListYoudao(true);
    const auto transYoudaoTargetList = transListYoudao(false);

    // 设置当前选中的项
    w->cbb_source_tenent->setCurrentText(findKeyByValue(transTenentSourceList, CJ_GET_QSTR("recognition.image_translate.tencent_cloud.souce_language")));
    w->cbb_source_baidu->setCurrentText(findKeyByValue(transBaiduSourceList, CJ_GET_QSTR("recognition.image_translate.baidu_cloud.souce_language")));
    w->cbb_source_youdao->setCurrentText(findKeyByValue(transYoudaoSourceList, CJ_GET_QSTR("recognition.image_translate.youdao_cloud.souce_language")));

    w->cbb_target_tenent->setCurrentText(findKeyByValue(transTenentTargetList, CJ_GET_QSTR("recognition.image_translate.tencent_cloud.target_language")));
    w->cbb_target_baidu->setCurrentText(findKeyByValue(transBaiduTargetList, CJ_GET_QSTR("recognition.image_translate.baidu_cloud.target_language")));
    w->cbb_target_youdao->setCurrentText(findKeyByValue(transYoudaoTargetList, CJ_GET_QSTR("recognition.image_translate.youdao_cloud.target_language")));

    CJ_SET("recognition.image_translate.use_engine", data.toStdString());
}

void SettingUI::onExtractTextLeID(const QString &arg1)
{
    const QString data = ui_sub_extract_text->cbbExtractText->currentData().toString();
    if (data == "tencent_cloud") {
        CJ_SET("recognition.extract_text.account.tencent_cloud.id", CJ.encryptString(arg1));
    } else if (data == "baidu_cloud") {
        CJ_SET("recognition.extract_text.account.baidu_cloud.id", CJ.encryptString(arg1));
    } else if (data == "offline_ocr") {
        // nothing
    }
}

void SettingUI::onExtractTextLeKey(const QString &arg1)
{
    const QString data = ui_sub_extract_text->cbbExtractText->currentData().toString();
    if (data == "tencent_cloud") {
        CJ_SET("recognition.extract_text.account.tencent_cloud.key", CJ.encryptString(arg1));
    } else if (data == "baidu_cloud") {
        CJ_SET("recognition.extract_text.account.baidu_cloud.key", CJ.encryptString(arg1));
    } else if (data == "offline_ocr") {
        // nothing
    }
}

void SettingUI::onImgTransTextLeID(const QString &arg1)
{
    const QString data = ui_sub_image_translate->cbbImgTrans->currentData().toString();

    if (data == "tencent_cloud") {
        CJ_SET("recognition.image_translate.tencent_cloud.id", CJ.encryptString(arg1));
    } else if (data == "baidu_cloud") {
        CJ_SET("recognition.image_translate.baidu_cloud.id", CJ.encryptString(arg1));
    } else if (data == "youdao_cloud") {
        CJ_SET("recognition.image_translate.youdao_cloud.id", CJ.encryptString(arg1));
    }
}

void SettingUI::onImgTransTextLeKey(const QString &arg1)
{
    const QString data = ui_sub_image_translate->cbbImgTrans->currentData().toString();
    if (data == "tencent_cloud") {
        CJ_SET("recognition.image_translate.tencent_cloud.key", CJ.encryptString(arg1));
    } else if (data == "baidu_cloud") {
        CJ_SET("recognition.image_translate.baidu_cloud.key", CJ.encryptString(arg1));
    } else if (data == "youdao_cloud") {
        CJ_SET("recognition.image_translate.youdao_cloud.key", CJ.encryptString(arg1));
    }
}

void SettingUI::onExtractTextTokenToggled(bool checked)
{
    ui_sub_extract_text->gbAccount->setVisible(checked);
}

void SettingUI::onImgTransTokenToggled(bool checked)
{
    ui_sub_image_translate->gbAccount->setVisible(checked);
}


void SettingUI::onImageQualityValueChanged(int arg1)
{
    CJ_SET("output.image_quality", arg1);
}

void SettingUI::onLineEditManualSaveFileName(const QString &arg1)
{
    CJ_SET("output.manual_save.file_name", arg1.toStdString());
    const auto& text= formatToFileName(arg1);
    ui_sub_output->lab_manual_save_file_name_preview->setText(text);
    ui_sub_output->lab_manual_save_file_name_preview->setToolTip(text);
}

void SettingUI::onRemeberLastImageExtension(bool checked)
{
    CJ_SET("output.manual_save.remeber_last_image_extension", checked);
}

void SettingUI::onLineEditQuickSavePath(const QString &arg1)
{
    CJ_SET("output.quick_save.path", arg1.toStdString());
    const auto& text= formatToFileName(arg1);
    ui_sub_output->lab_quick_save_path_preview->setText(text);
    ui_sub_output->lab_quick_save_path_preview->setToolTip(text);
}

void SettingUI::onQuickSaveShowNotification(bool checked)
{
    CJ_SET("output.quick_save.show_notification", checked);
}

void SettingUI::onQuickSaveOpenFolder()
{
    const auto& path = CJ_GET_QSTR("output.quick_save.path");
    QFileInfo fileInfo(path); // 使用 QFileInfo 提取路径部分
    QString directoryPath = fileInfo.absolutePath();

    QUrl url = QUrl::fromLocalFile(directoryPath);
    QDesktopServices::openUrl(url);
}

void SettingUI::onQuickSaveChangeFolder()
{
    const auto& path = CJ_GET_QSTR("output.quick_save.path");
    QFileInfo fileInfo(path); // 使用 QFileInfo 提取路径部分
    QString directoryPath = fileInfo.absolutePath();

    QString selectedDirectory = QFileDialog::getExistingDirectory(this, tr("Select Quick Save Directory"), directoryPath);

    if (selectedDirectory.isEmpty()) return;
    else CJ_SET("output.quick_save.path", QString(selectedDirectory + "/" + fileInfo.fileName()).toStdString());
    updateSubOutputUI();
}

void SettingUI::onLineEditAutoSavePath(const QString &arg1)
{
    CJ_SET("output.auto_save.path", arg1.toStdString());

    const auto& text= formatToFileName(arg1);
    ui_sub_output->lab_auto_save_path_preview->setText(text);
    ui_sub_output->lab_auto_save_path_preview->setToolTip(text);
}

void SettingUI::onAutoSaveSetDiasble(bool arg1)
{
    CJ_SET("output.auto_save.enable", arg1);
}

void SettingUI::onAutoSaveOpenFolder()
{
    const auto& path = CJ_GET_QSTR("output.auto_save.path");
    QFileInfo fileInfo(path); // 使用 QFileInfo 提取路径部分
    QString directoryPath = fileInfo.absolutePath();

    QUrl url = QUrl::fromLocalFile(directoryPath);
    QDesktopServices::openUrl(url);
}

void SettingUI::onAutoSaveChangeFolder()
{
    const auto& path = CJ_GET_QSTR("output.auto_save.path");
    QFileInfo fileInfo(path); // 使用 QFileInfo 提取路径部分
    QString directoryPath = fileInfo.absolutePath();

    QString selectedDirectory = QFileDialog::getExistingDirectory(this, tr("Select Auto Save Directory"), directoryPath);

    if (selectedDirectory.isEmpty()) return;
    else CJ_SET("output.auto_save.path", QString(selectedDirectory + fileInfo.fileName()).toStdString());
    updateSubOutputUI();
}

void SettingUI::onKeySeqChanged(const QKeySequence &keySequence)
{
    ShortcutLineEdit* keyEdit = qobject_cast<ShortcutLineEdit*>(sender());
    if (!keyEdit) return;

    HotKeyType type;
    QLabel *lab = nullptr;
    QString  name;
    if (keyEdit == ui_sub_shortcut->hte_cpature) {
        type = HotKeyType::HKT_capture;
        name = "shortcuts.capture";
        lab = ui_sub_shortcut->lab_cpature;
    } else if (keyEdit == ui_sub_shortcut->hte_delay_capture) {
        type = HotKeyType::HKT_delay_capture;
        name = "shortcuts.delay_capture";
        lab = ui_sub_shortcut->lab_delay_capture;
    } else if (keyEdit == ui_sub_shortcut->hte_scroll_capture) {
        type = HotKeyType::HKT_scroll_capture;
        name = "shortcuts.scroll_capture";
        lab = ui_sub_shortcut->lab_scroll_capture;
    } else if (keyEdit == ui_sub_shortcut->hte_image_i18n_capture) {
        type = HotKeyType::HKT_image_translate_capture;
        name = "shortcuts.image_translate_capture";
        lab = ui_sub_shortcut->lab_image_i18n_capture;
    } else if (keyEdit == ui_sub_shortcut->hte_extract_text_capture) {
        type = HotKeyType::HKT_extract_text_capture;
        name = "shortcuts.extract_text_capture";
        lab = ui_sub_shortcut->lab_extract_text_capture;
    } else if (keyEdit == ui_sub_shortcut->hte_open_extract_text) {
        type = HotKeyType::HKT_open_extract_text;
        name = "shortcuts.open_extract_text";
        lab = ui_sub_shortcut->lab_open_extract_text;
    } else {
        qDebug() << "keyEdit does not any know XKeySequenceEdit object!";
    }

    const bool& resetOK = COMM.resetShortcut(keySequence, type);

    if (keySequence.isEmpty()) return;  // delete 按键，会将之前也热键取消掉
    if (resetOK) CJ.setKeyValue(name, keySequence.toString().toStdString());
    setHotkeyIconStatus(lab, type);
}

void SettingUI::onAutoCheckUpdateClicked(bool checked)
{
    setCheckUpdateStatus();
    CJ_SET("update.enable_auto_check", checked);
}

void SettingUI::onDayValueChanged(int arg1)
{
    CJ_SET("update.day", arg1);
}

void SettingUI::onJoinInsiderProgramToggled(bool checked)
{
    CJ_SET("update.join_inside", checked);
}

// 0-NoProxy  1-SystemProxy,  2-HTTPS  3-SOCKET5
void SettingUI::onSetProxy()
{
    VersionUpdater::ProxyType proxyType = ui_sub_update->cbbProxyType->currentData().value<VersionUpdater::ProxyType>();
    QString ip = ui_sub_update->leIP->text();
    int port = ui_sub_update->sbPort->value();

    COMM.verUpdate()->setProxy(proxyType, ip, port);
    setServerIPStatus();
    CJ_SET("update.porxy.type", int(proxyType));
    CJ_SET("update.porxy.server", ip.toStdString());
    CJ_SET("update.porxy.port", port);
}

void SettingUI::setServerIPStatus()
{
    VersionUpdater::ProxyType proxyType = ui_sub_update->cbbProxyType->currentData().value<VersionUpdater::ProxyType>();
    bool disable = (proxyType == VersionUpdater::NoProxy || proxyType == VersionUpdater::SystemProxy) ? true : false;
    ui_sub_update->leIP->setDisabled(disable);
    ui_sub_update->sbPort->setDisabled(disable);
}

void SettingUI::onTestReleased()
{
    const auto& url1 = CJ_GET_QSTR("update.porxy.url_test1");
    const auto& url2 = CJ_GET_QSTR("update.porxy.url_test2");
    const auto& url3 = CJ_GET_QSTR("update.porxy.url_test3");
    // 访问验证测试网络
    QStringList urlsToTest = {url1, url2, url3};
    COMM.verUpdate()->testUrlConnectivity(urlsToTest);
}

void SettingUI::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (!ui_sub_update->downProgessDlg->isVisible())
        ui_sub_update->downProgessDlg->setVisible(true);

    int progress = 0;
    if (bytesTotal > 0) {
        progress = static_cast<int>((bytesReceived * 100) / bytesTotal);
        qDebug() << "Download progress:" << bytesReceived << "/" << bytesTotal << progress << "%";
    } else {
        qDebug() << "Download progress:" << bytesReceived << "/Unknown" << "0%";
    }

    const QString name = COMM.verUpdate()->property("down_file_name").toString();
    QString text = QString("%1: %2/%3").arg(name).arg(bytesReceived).arg(bytesTotal);
    ui_sub_update->labDown->setText(text);
    ui_sub_update->progressBar->setValue(progress);
}

void SettingUI::onDownUrlReleased()
{
    QDesktopServices::openUrl(QUrl("https://github.com/XMuli/SunnyPages/releases"));  // 使用默认浏览器打开网址
}

void SettingUI::onCheckUpdateReleased()
{
    // 尝试验证和下载网络
    CJ_SET("update.last_check_time", QDateTime::currentDateTime().toString("yyyy/MM/dd hh:mm:ss:zzz").toStdString());
    COMM.verUpdate()->checkForUpdate(false);
}

void SettingUI::onLicensesRelease()
{
    static QPointer<LicenseUI> licenseUI = nullptr;
    if (!licenseUI) {
        licenseUI = new LicenseUI(nullptr);
        if (!licenseUI->isVisible()) licenseUI->show();
    }
}
void SettingUI::on_tabWidget_currentChanged(int index)
{
    QWidget *currentWidget = nullptr;
    // 隐藏所有子页面
    hideAllTabWidget();

    // 根据当前索引显示相应的页面
    switch(index) {
    case 0: currentWidget = ui->generalDlg; break;
    case 1: currentWidget = ui->interfaceDlg; break;
    case 2: currentWidget = ui->imageRecognitionDlg; break;
    case 3: currentWidget = ui->outputDlg; break;
    case 4: currentWidget = ui->shortcutDlg; break;
    case 5: currentWidget = ui->updateDlg; break;
    case 6: currentWidget = ui->aboutDlg; break;
    }

    if (!currentWidget)
        return;

    // 创建尺寸变化动画
    QPropertyAnimation *resizeAnimation = new QPropertyAnimation(this, "size");
    resizeAnimation->setDuration(300);  // 动画持续时间
    resizeAnimation->setStartValue(size());  // 当前大小
    resizeAnimation->setEndValue(currentWidget->sizeHint());  // 新的大小

    // 创建透明度变化动画
    QPropertyAnimation *fadeInAnimation = new QPropertyAnimation(currentWidget, "windowOpacity");
    fadeInAnimation->setDuration(300);  // 动画持续时间
    fadeInAnimation->setStartValue(0.0);  // 从透明开始
    fadeInAnimation->setEndValue(1.0);    // 到完全可见

    // 显示目标页面
    currentWidget->show();
    currentWidget->setWindowOpacity(0.0);  // 先设为透明

    // 同时执行尺寸变化和透明度动画
    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    group->addAnimation(resizeAnimation);
    group->addAnimation(fadeInAnimation);
    group->start(QAbstractAnimation::DeleteWhenStopped);

    // 调整窗口大小
    QTimer::singleShot(300, this, [this]() {
        // this->update();   // 尝试 Fix， 切换标签页会闪烁, 触发重绘
        // this->repaint();  // 强制立即绘制
        adjustSize();


    #ifdef Q_OS_WIN
        setFixedSize(size());
    #elif defined(Q_OS_UNIX)
        setMinimumWidth(760);
    #else
    #endif

//
    });
}



void SettingUI::onCbbImgTransSourceTenent(int index)
{
    CJ_SET("recognition.image_translate.tencent_cloud.souce_language", ui_sub_image_translate->cbb_source_tenent->currentData().toString().toStdString());
}


void SettingUI::onCbbImgTransTargetTenent(int index)
{
    CJ_SET("recognition.image_translate.tencent_cloud.target_language", ui_sub_image_translate->cbb_target_tenent->currentData().toString().toStdString());
}


void SettingUI::onCbbImgTransSourceBaidu(int index)
{
    CJ_SET("recognition.image_translate.baidu_cloud.souce_language", ui_sub_image_translate->cbb_source_baidu->currentData().toString().toStdString());
}


void SettingUI::onCbbImgTransTargetBaidu(int index)
{
    CJ_SET("recognition.image_translate.baidu_cloud.target_language", ui_sub_image_translate->cbb_target_baidu->currentData().toString().toStdString());
}


void SettingUI::onCbbImgTransSourceYoudao(int index)
{
    CJ_SET("recognition.image_translate.youdao_cloud.souce_language", ui_sub_image_translate->cbb_source_youdao->currentData().toString().toStdString());
}


void SettingUI::onCbbImgTransTargetYoudao(int index)
{
    CJ_SET("recognition.image_translate.youdao_cloud.target_language", ui_sub_image_translate->cbb_target_youdao->currentData().toString().toStdString());
}
