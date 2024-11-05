#include "tray.h"
#include <QAction>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QKeySequence>
#include <QShortcut>
#include <QTimer>
#include <QFont>
#include <QProcess>
#include <QDebug>
#include "communication.h"
#include "configjson.h"

void Tray::capture(const HotKeyType &type)
{
    qDebug() << "capture type:" << hotKeyTypeToString(type);

    if (type == HotKeyType::HKT_capture
        || type == HotKeyType::HKT_delay_capture
        || type == HotKeyType::HKT_image_translate_capture
        || type == HotKeyType::HKT_extract_text_capture) {
        if (!m_capture) m_capture = new Capture();


        if (type == HotKeyType::HKT_delay_capture) {
            qDebug() << "capture() [HKT_delay_capture]";
            const int s = CJ_GET("shortcuts.delay_capture_time_s").get<int>();
            QTimer::singleShot(s * 1000, this, [=]() { // 延时10秒（10000毫秒）
                qDebug() << "capture() [HKT_delay_capture]";

            #ifdef Q_OS_WIN
                m_capture->show();
            #else
                m_capture->showFullScreen();  // Linux 支持虚拟多屏，Mac 仅支持一个屏幕
            #endif
            });
        } else {

            #ifdef Q_OS_WIN
                m_capture->show();
            #else
                m_capture->showFullScreen();         // Linux supports virtual multi-screen, Mac only one screen
            #endif
        }

        if (type == HotKeyType::HKT_capture) {
            qDebug() << "capture() [HKT_capture]";
        } else if (type == HotKeyType::HKT_image_translate_capture) {
            qDebug() << "capture() [HKT_image_translate_capture]";
            m_capture->setProperty("image_translate_capture", true);
        } else if (type == HotKeyType::HKT_extract_text_capture) {
            m_capture->setProperty("extract_text_capture", true);
            qDebug() << "capture() [HKT_extract_text_capture]";
        }

    } else if (type == HotKeyType::HKT_delay_capture) {


    } else if (type == HotKeyType::HKT_scroll_capture) {
        qDebug() << "capture() [HKT_scroll_capture]";
    } else if (type == HotKeyType::HKT_open_extract_text) {
        COMM.onExtractText();
        qDebug() << "capture() [HKT_open_extract_text]";
    }

    if (!m_capture) return;
    if (!m_capture->isActiveWindow()) m_capture->activateWindow();
    if (m_capture->actionType() == ActionType::AT_picking_detection_windows_rect)
        m_capture->startEnumWindowsRect();

#ifdef QT_DEBUG
#else
    if (isSendUserData())
        m_dbAnalytics.sendData(hotKeyTypeToString(type).toStdString().data());
#endif

}

void Tray::setAppFont(const QString &tFont)
{
    QStringList list = tFont.isEmpty() ? CJ_GET_QSTR("general.font").split(",") : tFont.split(",");
    if (list.size() < 2) {
        list .clear();

#if defined(Q_OS_WIN)
        list << "Microsoft YaHei" << "9";
#elif defined(Q_OS_LINUX)
        list << "WenQuanYi Micro Hei" << "9";
#elif defined(Q_OS_MAC)
        list << "PingFang SC" << "11";
#endif

    }
    const QFont font(list.at(0), list.at(1).toInt());
    qApp->setFont(font);
    m_trayMenu->setFont(font);
}

void Tray::initUI()
{
    qApp->setStyleSheet(QString("QToolTip { background-color: %1; border: 1px solid black; }").arg(QPalette().color(QPalette::Window).name()));
    setAppFont("");
    QAction* capture        = new QAction(this);
    QAction* igmTrans       = new QAction(this);
    QAction* extractText    = new QAction(this);
    QAction* openOcrWindow  = new QAction(this);
    QAction* setting        = new QAction(this);
    QAction* restart        = new QAction(this);
    QAction* quit           = new QAction(this);
    capture->setObjectName("actCapture");
    igmTrans->setObjectName("actIgmTrans");
    extractText->setObjectName("actExtractText");
    openOcrWindow->setObjectName("actOpenOcrWindow");
    setting->setObjectName("actSetting");
    restart->setObjectName("actRestart");
    quit->setObjectName("actQuit");

    m_trayMenu->addAction(capture);
    m_trayMenu->addAction(igmTrans);
    m_trayMenu->addAction(extractText);
    m_trayMenu->addAction(openOcrWindow);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(setting);
    m_trayMenu->addAction(restart);
    m_trayMenu->addSeparator();
    m_trayMenu->addAction(quit);

    m_trayMenu->setStyleSheet("QMenu { background-color: #f0f0f0; color: black; border: 1px solid #a0a0a0; }"
                            "QMenu::item { padding: 5px 50px; }"
                            "QMenu::item:selected { background-color: #90c8f6; }");

    m_trayIcon->setIcon(QIcon(trayIconPath()));
    m_trayIcon->setContextMenu(m_trayMenu);

    onLanguageChange("");
    m_trayIcon->show();

    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &Tray::onTrayIcon);
    connect(capture, &QAction::triggered, this, &Tray::onCapture);
    connect(igmTrans, &QAction::triggered, this, [this](){ this->capture(HotKeyType::HKT_image_translate_capture);});
    connect(extractText, &QAction::triggered, [this](){ this->capture(HotKeyType::HKT_extract_text_capture);});
    connect(openOcrWindow, &QAction::triggered, &COMM, &Communication::onExtractText);
    connect(setting, &QAction::triggered, this, &Tray::onSetting);
    connect(restart, &QAction::triggered, this, &Tray::onRestart);
    connect(quit, &QAction::triggered, [](){ qApp->quit(); });
    connect(&COMM, &Communication::sigLanguageChange, this, [this]() { onLanguageChange("");});
    connect(&COMM, &Communication::sigShowSystemMessagebox, this, &Tray::onShowSystemMessagebox);
    connect(&COMM, &Communication::sigTrayIconColorChange, this, &Tray::onTrayIconColorChange);

#ifdef Q_OS_WIN  // Ensure proper removal of tray icon when program quits on Windows.
    connect(qApp, &QCoreApplication::aboutToQuit, m_trayIcon, &QSystemTrayIcon::hide);
#endif

    COMM.checkAllShortcutStatus();
    if (CJ_GET("about.first_run").get<bool>()) {
        emit COMM.sigShowSystemMessagebox(tr("%1 is runing").arg(XPROJECT_NAME), tr("You can control it via the tray icon."), 10 * 1000);
        CJ_SET("about.first_run", false);
    }

    // 1 分钟后开始自动检测新版本
    QTimer::singleShot(10 * 60 * 1000, this, []() {

        const bool b = COMM.verUpdate()->userAllowCheckUpdate();
        qDebug() << "[userAllowCheckUpdate]: " <<  (b ? "true" : "false");
        if (b) {
            COMM.verUpdate()->checkForUpdate(true);
        }
    });

#ifdef QT_DEBUG
#else
    m_dbAnalytics.sendData("start");
#endif

}

// 是否满足发送时间： 时间至少属于第二天就行
const bool Tray::isSendUserData()
{
    QString format = "yyyy-MM-dd HH:mm:ss";
    QString lastTimeStr = CJ_GET_QSTR("about.info.time");
    if (lastTimeStr.isEmpty())  // 如果 lastTimeStr 为空，直接返回 true
        return true;

    // 获取当前时间的QDateTime对象
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QDateTime lastDateTime = QDateTime::fromString(lastTimeStr, format);

    // 检查解析是否成功
    if (!lastDateTime.isValid()) {
        qWarning() << "Invalid date format.";
        return false;
    }

    // 计算日期差异
    QDate lastDate = lastDateTime.date();
    QDate currentDate = currentDateTime.date();

    // 检查当前时间是否已经跨过了第二天的00:00
    if (currentDate > lastDate)
        return true;

    return false;
}

QString Tray::trayIconPath()
{
    QString suffix = ".svg";
#ifdef Q_OS_LINUX
    suffix = ".png";
#endif

    const auto& iconColor = CJ_GET_QSTR("interface.display.tray_icon");

    QString name = "logo";
    if (iconColor == "auto") {
        QString themeColor = getSystemTheme();
        if (themeColor == "light") name = "logo_balck";
        else if (themeColor == "dark") name = "logo_white";
    } else if (iconColor == "logo_balck") {
        name = "logo_balck";
    } else if (iconColor == "logo_white") {
        name = "logo_white";
    }

    return ":/logo/" + name + suffix;
}

void Tray::onCapture()
{
    capture();
}

void Tray::onSetting()
{
    if (!m_setting) m_setting = new SettingNavUI();
    // m_setting->adjustSize();
    m_setting->show();
}

void Tray::onRestart()
{
    CJ.onSyncToFile();
    const QString& path = qApp->applicationFilePath();
    QProcess::startDetached(path, QStringList());
    QCoreApplication::quit();
}

void Tray::onShowSystemMessagebox(const QString &title, const QString &msg, const int& msecs)
{
    m_trayIcon->showMessage(title, msg, QIcon(":/logo/logo.svg"), msecs);
}

void Tray::onTrayIcon(QSystemTrayIcon::ActivationReason reason)
{
    if (QSystemTrayIcon::Trigger == reason) {  //  鼠标单击
        onCapture();
    }
}

void Tray::onTrayIconColorChange(QString text)
{
    if (m_trayIcon)
        m_trayIcon->setIcon(QIcon(trayIconPath()));
}

void Tray::onLanguageChange(const QString qmName)
{
    Q_UNUSED(qmName)
    QAction * actCapture       = findChild<QAction*>("actCapture");
    QAction * actIgmTrans      = findChild<QAction*>("actIgmTrans");
    QAction * actExtractText   = findChild<QAction*>("actExtractText");
    QAction * actOpenOcrWindow = findChild<QAction*>("actOpenOcrWindow");
    QAction * actSetting       = findChild<QAction*>("actSetting");
    QAction * actRestart       = findChild<QAction*>("actRestart");
    QAction * actQuit          = findChild<QAction*>("actQuit");

    m_trayIcon->setToolTip(tr("Sunny Capture %1").arg(XPROJECT_VERSION));
    if (actCapture) actCapture->setText(tr("Capture"));
    if (actIgmTrans) actIgmTrans->setText(tr("Image translation"));
    if (actExtractText) actExtractText->setText(tr("Extract Text"));
    if (actOpenOcrWindow) actOpenOcrWindow->setText(tr("Open OCR Window"));
    if (actSetting) actSetting->setText(tr("Setting"));
    if (actRestart) actRestart->setText(tr("Restart"));
    if (actQuit) actQuit->setText(tr("Quit"));
}

Tray::Tray(QObject *parent)
    : QObject(parent)
    , m_trayMenu(new QMenu())
    , m_trayIcon(new QSystemTrayIcon(this))
    , m_setting(nullptr)
    , m_capture(nullptr)
{
    initUI();
}

Tray::~Tray()
{
    if (m_trayMenu) m_trayMenu->deleteLater();
    if (m_trayIcon) m_trayIcon->deleteLater();
    if (m_setting) m_setting->deleteLater();
    if (m_capture) m_capture->deleteLater();
    CJ.onSyncToFile();
}
