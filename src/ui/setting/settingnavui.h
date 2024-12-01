#ifndef SETTINGNAVUI_H
#define SETTINGNAVUI_H

#include <QWidget>
#include <QBoxLayout>
#include <QLabel>
#include <QTreeWidgetItem>
#include "communication.h"

namespace Ui {
class SettingNavUI;
class SettingUI;
class SubGeneral;
class SubInterface;
class SubOutput;
class SubShortcut;
class SubUpdate;
class SubAbout;

class SubExtractText;
class SubImageTranslate;
}

class SettingNavUI : public QWidget
{
    Q_OBJECT

public:
    explicit SettingNavUI(QWidget *parent = nullptr);
    ~SettingNavUI();

private:
    void initUI();
    void initSubGeneralUI();
    void initSubInterfaceUI();
    void initSubOutputUI();
    void initSubShotrcutUI();
    void initSubUpdateUI();
    void initSubAboutUI();
    void hideAllTabWidget();
    void updateI18nAllQCombobox();

    void initSubExtractTextUI();
    void initSubImageTranslateUI();

    void updateSubOutputUI();      // 刷新互动关联的的 UI 控件

    void setHotkeyIconStatus(QLabel * lab, const HotKeyType &type);
    void setCheckUpdateStatus();  // 自动禁用检查相关按钮
    void setServerIPStatus();     // 自动禁用代理相关控件

protected:
    void closeEvent(QCloseEvent *e) override;

private slots:
    // sub_general.ui
    void onLanguageChanged(const QString &arg1);
    void onFontChanged();
    void onAutostart(bool checked);
    //sub_interface.ui
    void onTrayIconCurrentIndexChanged(int index);
    void onThemeColorChanged(const QColor& color);

    void onBorderColor(int index);
    void onBorderWidth(int arg1);
    void onCrosshairColor(int index);
    void onCrosshairWidth(int arg1);
    void onCrosshairVisable(bool checked);

    void onMagnifierColorCalueChanged(const QString &arg1);
    void onNoSharp(bool checked);
    void onUppercaseHex(bool checked);
    void onShowUsageTips(bool checked);

    void onAutoDetectWindows(int id);

    // sub_image_recognition.ui: sub_extract_text.ui + sub_image_translate.ui
    void onCbExtractTextCurrentIndexChanged(int index);
    void onCbImgTransCurrentIndexChanged(int index);

    void onExtractTextLeID(const QString &arg1);
    void onExtractTextLeKey(const QString &arg1);

    void onImgTransTextLeID(const QString &arg1);
    void onImgTransTextLeKey(const QString &arg1);

    void onExtractTextTokenToggled(bool checked);
    void onImgTransTokenToggled(bool checked);

    void onCbbImgTransSourceTenent(int index);
    void onCbbImgTransTargetTenent(int index);
    void onCbbImgTransSourceBaidu(int index);
    void onCbbImgTransTargetBaidu(int index);
    void onCbbImgTransSourceYoudao(int index);
    void onCbbImgTransTargetYoudao(int index);

    //sub_output.ui
    void onImageQualityValueChanged(int arg1);
    void onLineEditManualSaveFileName(const QString &arg1);
    void onRemeberLastImageExtension(bool checked);

    void onLineEditQuickSavePath(const QString &arg1);
    void onQuickSaveShowNotification(bool checked);
    void onQuickSaveOpenFolder();
    void onQuickSaveChangeFolder();

    void onLineEditAutoSavePath(const QString &arg1);
    void onAutoSaveSetDiasble(bool arg1);
    void onAutoSaveOpenFolder();
    void onAutoSaveChangeFolder();

    // sub_shortcut.ui
    void onKeySeqChanged(const QKeySequence &keySequence);
    // sub_update.ui
    void onAutoCheckUpdateClicked(bool checked);
    void onDayValueChanged(int arg1);
    void onJoinInsiderProgramToggled(bool checked);

    void onSetProxy();
    void onTestReleased();
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void onDownUrlReleased();
    void onCheckUpdateReleased();
    // sub_about.ui
    void onLicensesRelease();

private:
    Ui::SettingNavUI *ui;

    Ui::SubGeneral*           ui_sub_general;
    Ui::SubInterface*         ui_sub_interface;
    Ui::SubExtractText*       ui_sub_extract_text;    // 2
    Ui::SubImageTranslate*    ui_sub_image_translate; // 2
    Ui::SubOutput*            ui_sub_output;
    Ui::SubShortcut*          ui_sub_shortcut;
    Ui::SubUpdate*            ui_sub_update;
    Ui::SubAbout*             ui_sub_about;

    QTreeWidgetItem* m_itemGeneral;
    QTreeWidgetItem* m_itemInterface;
    QTreeWidgetItem* m_itemExtractText;
    QTreeWidgetItem* m_itemImageTrans;
    QTreeWidgetItem* m_itemOutput;
    QTreeWidgetItem* m_itemShortcuts;
    QTreeWidgetItem* m_itemUpdates;
    QTreeWidgetItem* m_itemAbout;
};

#endif // SETTINGNAVUI_H
