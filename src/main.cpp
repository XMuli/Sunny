#include <QApplication>
#include <QSystemSemaphore>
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
#include "qhotkey.h"

int main(int argc, char* argv[])
{
    qApp->setAttribute(Qt::AA_UseHighDpiPixmaps);
    qApp->setOrganizationName(QStringLiteral("XMuli")); // 因多处使用 QSettings，故声明组织等信息
    qApp->setOrganizationDomain(QStringLiteral("github.com/XMuli"));
    QApplication a(argc, argv);
    a.setQuitOnLastWindowClosed(false); // fix: 默认情况下，当关闭最后一个窗口时，Qt 应用程序会自动退出

    QSharedMemory sharedMemory;
    QSystemSemaphore systemSemaphore(szUniqueKey, 1, QSystemSemaphore::Open);
    detectionSingApp(sharedMemory, systemSemaphore);
#if defined (Q_OS_LINUX)
    CJ.initPrepare();
#endif

    CJ.readFromFile();
    CJ.writeToFile(); // 写入完整的 m_j
    CJ.initOutputDefaulValue(); // 完整的 m_j = 读取 .josn + 填充为空 path 的一些路len径

    COMM.loadTranslation("");
    TRAY;
    TRAY.onSetting();
    // TRAY.onCapture();

    // QHotkey* m_hkCapture = new QHotkey(QString("F1"), true, qApp);
    // QHotkey*  m_hkDelayCapture = new QHotkey(QString("F1"), true, qApp);

    // qDebug() << m_hkCapture << m_hkCapture->isRegistered() << m_hkCapture->shortcut().toString();
    // qDebug() << m_hkDelayCapture << m_hkDelayCapture->isRegistered() << m_hkCapture->shortcut().toString();


    // OcrUI ocrUI;
    // ocrUI.show();

    // PinUI pinUI;
    // pinUI.show();

    systemSemaphore.release();
    return a.exec();
}
