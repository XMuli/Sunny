#include <iostream>
#include <windows.h>
#include <string>
#include <QApplication>
#include "ui/main/mainwin.h"
#include "ui/setting/settingui.h"
#include "ui/tray/tray.h"
#include "communication.h"
#include "configjson.h"

#include "ocr/offline_ocr/paddleocr.h"
#include "ui/ocr/xocrwidget.h"


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    XOcrWidget xOcrWidget;
    xOcrWidget.show();



    return a.exec();
}
