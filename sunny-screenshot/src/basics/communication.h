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
#include "qhotkey.h"
#include "../process/network/version_updater/versionupdater.h"
#include "../ui/capture/ocr/ocrui.h"


#define COMM Communication::instance()

enum class HotKeyType{
    HKT_capture,                    // 正常的立刻截图，不会有任何预设
    HKT_delay_capture,              // 延迟    截图: 计时器 + HKT_capture 截图效果
    HKT_scroll_capture,             // 滚动    截图
    HKT_image_translate_capture,    // 图片翻译
    HKT_extract_text_capture,       // OCR    截图:
    HKT_open_extract_text           // 打开 OCR 窗口
};


QString hotKeyTypeToString(const HotKeyType& hotKeyType);


class Communication : public QObject
{
    Q_OBJECT
public:
    void loadTranslation(const QString& language);
    QString toLocaleNameByKey(const QString& language);
    QString toLocaleNameByVal(const QString& locale);
    void trialVersion();
    void setAppFont(const QString& font);
    static Communication &instance(); // signle
    QPointer<VersionUpdater> verUpdate() const;
    void extractTextLoadImage(const QPixmap& pix);  // OCRUI 导入具体识别图片

    bool resetShortcut(const QKeySequence &keySequence, const HotKeyType& type);
    bool shortcutStatus(const HotKeyType& type) const ;
    void checkAllShortcutStatus();

public slots:
    void onExtractText();

signals:
    void sigTrayIconColorChange(const QString str);
    void sigLanguageChange(const QString qmFile);
    void sigShowSystemMessagebox(const QString &title, const QString &msg, const int& msecs = 10*1000); // 系统消息通知

    void sigOcrFinished(const QString& text, const QString& path);   // 提取文本保存成功 OCR
    void sigImgTransFinshed(const QString& path);                    // 图片翻译为图片保存成功

private:
    void init();

private:
    explicit Communication(QObject *parent = nullptr);
    virtual ~Communication();
    Communication(const Communication&) = delete;
    Communication& operator=(const Communication&) = delete;
    Communication(Communication&&) = delete;
    Communication& operator=(Communication&&) = delete;

private:
    QHotkey*                  m_hkCapture;
    QHotkey*                  m_hkDelayCapture;
    QHotkey*                  m_hkScrollCapture;
    QHotkey*                  m_hkImageTranslateCapture;
    QHotkey*                  m_hkExtractTextCapture;
    QHotkey*                  m_hkOpenExtractText;
    QPointer<VersionUpdater>  m_verUpdate;
    QPointer<OcrUI>           m_ocrUI;     // tray 和 工具栏都需要，故放此
};

std::map<QString, QString> languageMap();

#endif // COMMUNICATION_H
