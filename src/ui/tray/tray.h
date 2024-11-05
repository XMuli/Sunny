#ifndef TRAY_H
#define TRAY_H

#include <QMenu>
#include <QObject>
#include <QPointer>
#include <QSystemTrayIcon>
#include "../setting/settingui.h"
#include "../setting/settingnavui.h"
#include "../capture/capture.h"
#include "../../data_analytics/dbanalytics.h"

#define TRAY Tray::instance()

class Tray : public QObject
{
    Q_OBJECT

public:
    void setAppFont(const QString& tFont);
    void capture(const HotKeyType& type = HotKeyType::HKT_capture);

private:
    void initUI();
    const bool isSendUserData();
    QString trayIconPath();

public slots:
    void onCapture();
    void onSetting();
    void onRestart();
    void onShowSystemMessagebox(const QString &title, const QString &msg, const int &msecs = 6000); // 系统消息通知
    void onTrayIcon(QSystemTrayIcon::ActivationReason reason);
    void onTrayIconColorChange(QString text);
    void onLanguageChange(const QString qmName);

public:
    static Tray &instance() {
        static Tray instance;
        return instance;
    };

protected:
    explicit Tray(QObject *parent = nullptr);
    virtual ~Tray();

    Tray(const Tray&) = delete;
    Tray& operator=(const Tray&) = delete;
    Tray(Tray&&) = delete;
    Tray& operator=(Tray&&) = delete;

private:
    QPointer<QMenu>                  m_trayMenu;
    QPointer<QSystemTrayIcon>        m_trayIcon;
    QPointer<SettingNavUI>              m_setting;
    QPointer<Capture>                m_capture;
    DbAnalytics                      m_dbAnalytics;
};

#endif // TRAY_H
