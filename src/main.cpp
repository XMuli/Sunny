#include <QApplication>
#include "singleapplication.h"
#include "ui/setting/settingui.h"
#include "ui/capture/capture.h"
#include "ui/tray/tray.h"
#include "communication.h"
#include "configjson.h"
#include "basics/xapphelper.h"
#include "ui/capture/tool_bar/toolbar.h"
#include "ui/capture/ocr/ocrui.h"
#include "imagefilter.h"
#include "ui/capture/pin/pinui.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsTextItem>
#include <QTextCursor>
#include <QFont>
#include <QTextCharFormat>
#include <QStyleFactory>
#include "qhotkey.h"

#include "xlog/xlog.h"
#include "easylogging++.h"
INITIALIZE_EASYLOGGINGPP    // easylogging++.h 和此宏，必须放在 main.cpp 中

int main(int argc, char* argv[])
{
    qApp->setAttribute(Qt::AA_UseHighDpiPixmaps);
    qApp->setOrganizationName(QStringLiteral("XMuli")); // 因多处使用 QSettings，故声明组织等信息
    qApp->setOrganizationDomain(QStringLiteral("github.com/XMuli"));
    SingleApplication a(argc, argv);
    a.setQuitOnLastWindowClosed(false); // fix: 默认情况下，当关闭最后一个窗口时，Qt 应用程序会自动退出

#ifdef _MSC_VER
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler); //注冊异常捕获函数
#endif

// #ifdef QT_DEBUG
#if 0
    // qInstallMessageHandler(customQtMessageHandler);
    // qSetMessagePattern("[%{type}] [%{file} %{line}] %{message} ");
    qSetMessagePattern("[%{type} %{line}] %{message} ");
#else
    // QtCrator 左侧 Project-Run-Run in Terminal 选项勾选即可，即可 F5 终端调试出现
    START_EASYLOGGINGPP(argc, argv);
    qInstallMessageHandler(easylogingppMessageHandler);
    setEasyloggingppConfig();
#endif

#if defined (Q_OS_LINUX)
    if (XLINUX_DISTRO == "deepin_uos")
        a.setStyle(QStyleFactory::create("Fusion"));
    CJ.initPrepare();
#endif

    CJ.readFromFile();
    CJ.writeToFile(); // 写入完整的 m_j
    CJ.initOutputDefaulValue(); // 完整的 m_j = 读取 .josn + 填充为空 path 的一些路len径

    COMM.loadTranslation("");
    COMM.trialVersion();
    TRAY;
    // TRAY.onSetting();

    // PinUI pinUI;
    // pinUI.show();
    return a.exec();
}

