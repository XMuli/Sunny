#include <QApplication>
#include <QSystemSemaphore>
#include "ui/main/mainwin.h"
#include "ui/setting/settingui.h"
#include "ui/capture/capture.h"
#include "ui/tray/tray.h"
#include "communication.h"
#include "configjson.h"
#include "basics/xapphelper.h"
#include "ui/capture/tool_bar/toolbar.h"
#include "ui/capture/ocr/ocrui.h"
#include "imagefilter.h"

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
    // TRAY;
    TRAY.onCapture();

    // OcrUI ocrUI;
    // ocrUI.show();

    // QImage image("C:/Users/Venn/Downloads/wiki定义图像.png");
    // float radius = 10.0f; // 阴影模糊的半径
    // QColor shadowColor(0, 0, 0, 0.1 * 255); // 半透明黑色阴影
    // ImageFilter::shadowBlur(image, radius, shadowColor);

    // 创建一个 200x200 像素的图像，格式为 ARGB32
    QImage image(200, 200, QImage::Format_ARGB32);
    image.fill(Qt::transparent); // 填充透明背景

    // 使用 QPainter 绘制自定义图形
    QPainter painter(&image);
    painter.setPen(QPen(QColor(0, 255, 0, 255), 2));
    painter.setBrush(QColor(255, 0, 0, 255)); // 红色填充
    painter.drawRect(50, 50, 100, 100); // 绘制一个 100x100 像素的红色矩形
    painter.end();

    // 设置阴影模糊的半径和颜色
    float radius = 1.0f; // 阴影模糊的半径
    QColor shadowColor(255, 255, 255, 0.3 * 255);

    // 对图像应用阴影模糊效果
    ImageFilter::shadowBlur(image, radius, shadowColor);

    image.save("D:/output_image.png");
    qDebug() << "D:/output_image.png";

    systemSemaphore.release();
    return a.exec();
}
