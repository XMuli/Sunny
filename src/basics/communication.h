// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2024-2024 XMuli
// SPDX-GitHub: https://github.com/XMuli
// SPDX-Author: XMuli <xmulitech@gmail.com>

#ifndef COMMUNICATION_H
#define COMMUNICATION_H
// #include <map>
#include <QObject>
#include <QString>
#include <QPointer>
#include "../process/network/version_updater/versionupdater.h"
#include "../ui/capture/ocr/ocrui.h"


#define COMM Communication::instance()

enum class HotKeyType{
    HKT_capture,                    // 正常的立刻截图，不会有任何预设
    HKT_delay_capture,              // 延迟    截图: 计时器 + HKT_capture 截图效果   （会受 custom_size_enable & custom_dealy 影响， [会无视] topleft_enable size_enable 的状态）
    HKT_custom_capture,             // 自定义  截图: 计时器 + 预设的窗口等大小 截图  （会受 custom_size_enable & custom_dealy & topleft_enable & size_enable 的影响）
    HKT_ocr_capture,                // OCR    截图:
    HKT_image_transltae_capture     // 图片翻译截图:
};


QString hotKeyTypeToString(const HotKeyType& hotKeyType);


class Communication : public QObject
{
    Q_OBJECT
public:
    void loadTranslation(const QString& language);
    QString toLocaleName(const QString& language);
    void trialVersion();
    void setAppFont(const QString& font);
    static Communication &instance(); // signle
    QPointer<VersionUpdater> verUpdate() const;
    void extractTextLoadImage(const QPixmap& pix);  // OCRUI 导入具体识别图片


public slots:
    void onExtractText();

signals:
    void sigLanguageChange(const QString qmFile);
    void sigShowSystemMessagebox(const QString &title, const QString &msg, const int& msecs); // 系统消息通知

private:
    explicit Communication(QObject *parent = nullptr);
    virtual ~Communication();
    Communication(const Communication&) = delete;
    Communication& operator=(const Communication&) = delete;
    Communication(Communication&&) = delete;
    Communication& operator=(Communication&&) = delete;

    QPointer<VersionUpdater>  m_verUpdate;
    QPointer<OcrUI>           m_ocrUI;     // tray 和 工具栏都需要，故放此
};

std::map<QString, QString> languageMap();

#endif // COMMUNICATION_H
