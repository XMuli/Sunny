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
#include "ui/capture/pin/pinui.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsTextItem>
#include <QTextCursor>
#include <QFont>
#include <QTextCharFormat>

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
    // TRAY.onCapture();

    // OcrUI ocrUI;
    // ocrUI.show();

    // PinUI pinUI;
    // pinUI.show();

    QGraphicsScene scene;
    QGraphicsView view(&scene);

    // 创建 QGraphicsTextItem
    QString text = "This is a test text";
    QGraphicsTextItem *textItem = new QGraphicsTextItem(text);
    scene.addItem(textItem);

    // 设置字体和文本格式
    QFont font("Arial", 30); // 增大字体以更好展示效果
    textItem->setFont(font);
    textItem->setDefaultTextColor(Qt::white); // 主文本颜色

    // 手动绘制描边效果
    QStringList outlinePositions = {"-1,-1", "1,1", "-1,1", "1,-1"}; // 四个方向
    foreach (QString pos, outlinePositions) {
        QGraphicsTextItem *outlineText = new QGraphicsTextItem(text);
        outlineText->setFont(font);
        outlineText->setDefaultTextColor(Qt::black); // 描边颜色
        scene.addItem(outlineText);

        int xOffset = pos.split(",")[0].toInt();
        int yOffset = pos.split(",")[1].toInt();
        outlineText->setPos(textItem->pos() + QPointF(xOffset, yOffset)); // 轻微偏移位置
    }

    // 使用 QTextCursor 操作文本样式
    QTextCursor cursor = textItem->textCursor();

    // 1. 加粗
    cursor.setPosition(0);  // 设置光标到文本开头
    cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 4); // 选择 "This"
    QTextCharFormat boldFormat;
    boldFormat.setFontWeight(QFont::Bold);
    cursor.mergeCharFormat(boldFormat);

    // 2. 倾斜
    cursor.setPosition(5);  // 设置光标到 "is"
    cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 2); // 选择 "is"
    QTextCharFormat italicFormat;
    italicFormat.setFontItalic(true);
    cursor.mergeCharFormat(italicFormat);

    // 3. 下划线
    cursor.setPosition(8);  // 设置光标到 "a"
    cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 1); // 选择 "a"
    QTextCharFormat underlineFormat;
    underlineFormat.setFontUnderline(true);
    cursor.mergeCharFormat(underlineFormat);

    // 4. 删除线
    cursor.setPosition(10);  // 设置光标到 "test"
    cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor, 4); // 选择 "test"
    QTextCharFormat strikeoutFormat;
    strikeoutFormat.setFontStrikeOut(true);
    cursor.mergeCharFormat(strikeoutFormat);

    // 设置文本颜色
    textItem->setTextCursor(cursor);

    view.show();

    systemSemaphore.release();
    return a.exec();
}
