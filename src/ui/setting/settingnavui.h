#ifndef SETTINGNAVUI_H
#define SETTINGNAVUI_H

#include <QWidget>

namespace Ui {
class SettingNavUI;
class SettingUI;
class SubGeneral;
class SubInterface;
class SubImageRecognition;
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

private:
    Ui::SettingNavUI *ui;

    Ui::SubGeneral*           ui_sub_general;
    Ui::SubInterface*         ui_sub_interface;
    Ui::SubImageRecognition*  ui_sub_image_recognition;
    Ui::SubOutput*            ui_sub_output;
    Ui::SubShortcut*          ui_sub_shortcut;
    Ui::SubUpdate*            ui_sub_update;
    Ui::SubAbout*             ui_sub_about;

    Ui::SubExtractText*       ui_sub_extract_text;
    Ui::SubImageTranslate*    ui_sub_image_translate;
};

#endif // SETTINGNAVUI_H
