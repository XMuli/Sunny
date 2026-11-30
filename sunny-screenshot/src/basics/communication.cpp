// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2024-2024 XMuli
// SPDX-GitHub: https://github.com/XMuli
// SPDX-Author: XMuli <xmulitech@gmail.com>

#include "communication.h"
#include <cstdlib> // 包含 exit 函数的头文件
#include <QLocale>
#include <QTranslator>
#include <QGuiApplication>
#include <QDebug>
#include <QMessageBox>
#include <QDate>
#include <QString>
#include "configjson.h"
#include "../ui/tray/tray.h"

Communication &Communication::instance()
{
    static Communication ins;
    return ins;
}

void Communication::loadTranslation(const QString &language)
{
    QString temp = language;
    if (language.isEmpty()) {
        temp = CJ_GET_QSTR("general.language");
        if (temp.isEmpty()) temp = toLocaleNameByVal(QLocale::system().name().toLower());
    }

    // 创建 QTranslator 对象
    static QTranslator* translator = nullptr;
    if (!translator) translator = new QTranslator(this);
    QString qmDir = qGuiApp->applicationDirPath() + "/translations/";
#if defined(Q_OS_LINUX)
    qmDir = QString("/usr/local/%1/translations/").arg(XPROJECT_NAME);
#endif

    const QString& qmName = QString("%1.qm").arg(toLocaleNameByKey(temp));
    const QString& qmPath = qmDir + qmName;
    qDebug() << "loadTranslation qmPath:" << qmPath;
    if (translator->load(qmPath)) {  // 加载翻译文件
        qApp->installTranslator(translator);
        emit COMM.sigLanguageChange(qmName);
        CJ_SET("general.language", temp.toStdString());
    }
}

QString Communication::toLocaleNameByKey(const QString &language)
{
    const auto& map = languageMap();
    auto it = map.find(language);
    return it != map.cend() ? it->second : "en_us";
}

QString Communication::toLocaleNameByVal(const QString &locale)
{
    const auto& map = languageMap();
    // 遍历 map 查找 value 对应的 key
    for (const auto& pair : map)
    {
        if (pair.second == locale)
            return pair.first; // 返回对应的 key
    }

    return "English"; // 如果没有找到对应的 value，返回空字符串
}

void Communication::trialVersion()
{
    // 设定检查的日期
    QDate checkDate(2025, 9, 30);
    QDate currentDate = QDate::currentDate();

    if (currentDate >= checkDate) {
        QString message = QObject::tr(
            "Your current version is outdated. Please download the latest version from "
            "<a href='https://sunny.xmuli.tech/'>https://sunny.xmuli.tech/</a> or contact developer at "
            "<a href='mailto:xmulitech@gmail.com'>xmulitech@gmail.com</a> for the download link."
            );

        QMessageBox msgBox;
        msgBox.setWindowTitle(QObject::tr("Version Update"));
        msgBox.setText(message);
        msgBox.setTextFormat(Qt::RichText);  // 使用富文本格式
        msgBox.setTextInteractionFlags(Qt::TextBrowserInteraction);  // 允许交互
        msgBox.setStandardButtons(QMessageBox::Ok);

        // 执行消息框，并在用户点击 OK 后退出程序
        if (msgBox.exec() == QMessageBox::Ok) {
            std::exit(0);
        }
    }
}

void Communication::setAppFont(const QString &font)
{
    TRAY.setAppFont(font);
}


Communication::Communication(QObject *parent)
    : QObject(parent)
    , m_hkCapture(new QHotkey(CJ_GET_QSTR("shortcuts.capture"), true, qApp))              //The hotkey will be automatically registered
    , m_hkDelayCapture(new QHotkey(CJ_GET_QSTR("shortcuts.delay_capture"), true, qApp))
    , m_hkScrollCapture(new QHotkey(CJ_GET_QSTR("shortcuts.scroll_capture"), true, qApp))
    , m_hkImageTranslateCapture(new QHotkey(CJ_GET_QSTR("shortcuts.image_translate_capture"), true, qApp))
    , m_hkExtractTextCapture(new QHotkey(CJ_GET_QSTR("shortcuts.extract_text_capture"), true, qApp))
    , m_hkOpenExtractText(new QHotkey(CJ_GET_QSTR("shortcuts.open_extract_text"), true, qApp))
    , m_verUpdate(new VersionUpdater(QString(XPROJECT_VERSION), this))
    , m_ocrUI(nullptr)
{
    init();
}

Communication::~Communication()
{
    if (m_ocrUI) m_ocrUI->deleteLater();
}

QPointer<VersionUpdater> Communication::verUpdate() const
{
    return m_verUpdate;
}

void Communication::extractTextLoadImage(const QPixmap &pix)
{
    if (pix.isNull() || !m_ocrUI) return;

    m_ocrUI->setLeftPixmap(pix, true);
    m_ocrUI->setRightText("");
}

bool Communication::resetShortcut(const QKeySequence &keySequence, const HotKeyType &type)
{
    bool ret = false;
    QHotkey* hk = nullptr;
    if (type == HotKeyType::HKT_capture) {
        hk = m_hkCapture;
    } else if (type == HotKeyType::HKT_delay_capture) {
        hk = m_hkDelayCapture;
    } else if (type == HotKeyType::HKT_scroll_capture) {
        hk = m_hkScrollCapture;
    } else if (type == HotKeyType::HKT_image_translate_capture) {
        hk = m_hkImageTranslateCapture;
    } else if (type == HotKeyType::HKT_extract_text_capture) {
        hk = m_hkExtractTextCapture;
    } else if (type == HotKeyType::HKT_open_extract_text) {
        hk = m_hkOpenExtractText;
    } else {
        qDebug() << QString("type %1 resetShortcut is empty!").arg(hotKeyTypeToString(type));
        return ret;
    }

    hk->resetShortcut();
    if (keySequence.isEmpty()) return true;  // delete 按键，会将之前也热键取消掉
    hk->setShortcut(keySequence, true);
    ret = hk->isRegistered();

    qDebug() << "type:" << hotKeyTypeToString(type) << "keySequence:" << keySequence.toString() << "hk->isRegistered():" << ret;
    return ret;
}

bool Communication::shortcutStatus(const HotKeyType &type) const
{
    bool ret = false;
    QHotkey* hk = nullptr;
    if (type == HotKeyType::HKT_capture) {
        hk = m_hkCapture;
    } else if (type == HotKeyType::HKT_delay_capture) {
        hk = m_hkDelayCapture;
    } else if (type == HotKeyType::HKT_scroll_capture) {
        hk = m_hkScrollCapture;
    } else if (type == HotKeyType::HKT_image_translate_capture) {
        hk = m_hkImageTranslateCapture;
    } else if (type == HotKeyType::HKT_extract_text_capture) {
        hk = m_hkExtractTextCapture;
    } else if (type == HotKeyType::HKT_open_extract_text) {
        hk = m_hkOpenExtractText;
    } else {
        qDebug() << QString("type %1 resetShortcut is empty!").arg(hotKeyTypeToString(type));
        return ret;
    }

    return hk->isRegistered();
}

void Communication::checkAllShortcutStatus()
{
    qDebug() << "m_hkCapture Is segistered:" << m_hkCapture->isRegistered() << m_hkCapture->shortcut().toString()
    << "\nm_hkDelayCapture Is segistered:" << m_hkDelayCapture->isRegistered() << m_hkDelayCapture->shortcut().toString()
    << "\nm_hkScrollCapture Is segistered:" << m_hkScrollCapture->isRegistered() << m_hkScrollCapture->shortcut().toString()
             << "\nm_hkImageTranslateCapture Is segistered:" << m_hkImageTranslateCapture->isRegistered() << m_hkImageTranslateCapture->shortcut().toString()
    << "\nm_hkExtractTextCapture Is segistered:" << m_hkExtractTextCapture->isRegistered() << m_hkExtractTextCapture->shortcut().toString()
    << "\nm_hkOpenExtractText Is segistered:" << m_hkOpenExtractText->isRegistered() << m_hkOpenExtractText->shortcut().toString();

    QString text = "";

#define CREAT_MSG(hotkeyPtr) \
    if (!b##hotkeyPtr) text += tr("Failed to register shortcut: %1\n").arg(str##hotkeyPtr);

// 定义一个宏来封装 QHotkey 状态检查和调试输出
#define CHECK_HOTKEY_STATUS(hotkeyPtr) \
    const bool b##hotkeyPtr = (hotkeyPtr)->isRegistered(); \
    const QString str##hotkeyPtr = (hotkeyPtr)->shortcut().toString(); \
    qDebug() << #hotkeyPtr << "Is registered:" << b##hotkeyPtr << str##hotkeyPtr; \
    if (!str##hotkeyPtr.isEmpty()) \
        CREAT_MSG(hotkeyPtr)

    CHECK_HOTKEY_STATUS(m_hkCapture)
    CHECK_HOTKEY_STATUS(m_hkDelayCapture)
    CHECK_HOTKEY_STATUS(m_hkScrollCapture)
    CHECK_HOTKEY_STATUS(m_hkImageTranslateCapture)
    CHECK_HOTKEY_STATUS(m_hkExtractTextCapture)
    CHECK_HOTKEY_STATUS(m_hkOpenExtractText)

    // CREAT_MSG(m_hkCapture)
    // CREAT_MSG(m_hkDelayCapture)
    // CREAT_MSG(m_hkScrollCapture)
    // CREAT_MSG(m_hkImageTranslateCapture)
    // CREAT_MSG(m_hkExtractTextCapture)
    // CREAT_MSG(m_hkOpenExtractText)
    if (!text.isEmpty()) emit sigShowSystemMessagebox(tr("ERROR"), text);
}

void Communication::onExtractText()
{
    if (!m_ocrUI) m_ocrUI = new OcrUI();
    m_ocrUI->show();
    m_ocrUI->activateWindow();
}


void Communication::init()
{
    connect(m_hkCapture, &QHotkey::activated, this, [](){ TRAY.capture(HotKeyType::HKT_capture); });
    connect(m_hkDelayCapture, &QHotkey::activated, this, [](){ TRAY.capture(HotKeyType::HKT_delay_capture); });
    connect(m_hkScrollCapture, &QHotkey::activated, this, [](){ TRAY.capture(HotKeyType::HKT_scroll_capture); });
    connect(m_hkImageTranslateCapture, &QHotkey::activated, this, [](){ TRAY.capture(HotKeyType::HKT_image_translate_capture); });
    connect(m_hkExtractTextCapture, &QHotkey::activated, this, [](){ TRAY.capture(HotKeyType::HKT_extract_text_capture); });
    connect(m_hkOpenExtractText, &QHotkey::activated, this, &Communication::onExtractText);
}


std::map<QString, QString> languageMap()
{
    static  std::map<QString, QString> map = {  {"English", "en_us"}
        , {"简体中文", "zh_cn"}
        , {"繁体中文", "zh_tw"}
        , {"Português Brasil", "pt_br"}     // Portuguese-Brazil 葡萄牙语-巴西
        , {"Deutsch", "de"}                 // 德语
    };
    return map;
}

QString hotKeyTypeToString(const HotKeyType &hotKeyType)
{
    switch (hotKeyType) {
    case HotKeyType::HKT_capture:
        return "HKT_capture";
    case HotKeyType::HKT_delay_capture:
        return "HKT_delay_capture";
    case HotKeyType::HKT_scroll_capture:
        return "HKT_scroll_capture";
    case HotKeyType::HKT_extract_text_capture:
        return "HKT_extract_text_capture";
    // case HotKeyType::HKT_image_transltae_capture:
    //     return "HKT_image_transltae_capture";
    default:
        return "Unknown";
    }
}
