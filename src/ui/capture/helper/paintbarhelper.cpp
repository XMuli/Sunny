// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2023-2024 XMuli
// SPDX-GitHub: https://github.com/XMuli/Sunny
// SPDX-Author: XMuli <xmulitech@gmail.com>

#include "paintbarhelper.h"
#include <vector>
#include <QFile>
#include <QIODevice>
#include <QByteArray>
#include <QSvgRenderer>
#include <QDomDocument>
#include <QPixmap>
#include <QPainter>
#include <QIcon>
#include <QDebug>
#include <QButtonGroup>
#include <QString>
#include <QSpacerItem>
#include <QDateTime>
#include <QSettings>
#include <QFileInfo>
#include "horspacerline.h"
#include "verlinewithspace.h"
#include "verspacerline.h"
#include "xtoolbutton.h"
#include "configjson.h"

// 使枚举支持自增操作(前缀自增运算符 ++channel)
OcrChannel& operator++(OcrChannel& channel)
{
    switch (channel)
    {
    case OcrChannel::OCR_baidu_high_precision_location:
        return channel = OcrChannel::OCR_baidu_standard_location;
    case OcrChannel::OCR_baidu_standard_location:
        return channel = OcrChannel::OCR_baidu_high_precision;
    case OcrChannel::OCR_baidu_high_precision:
        return channel = OcrChannel::OCR_baidu_standard;
    case OcrChannel::OCR_baidu_standard:
        return channel = OcrChannel::OCR_baidu_high_precision_location;
    }
    return channel; // 默认返回，虽然理论上不会到达这里
}

// 支持后缀自增运算符
OcrChannel operator++(OcrChannel& channel, int)
{
    OcrChannel old = channel;
    ++channel;
    return old;
}

ImageTranslateChannel& operator++(ImageTranslateChannel& channel)
{
    switch (channel)
    {
    case ImageTranslateChannel::ITC_baidu:
        return channel = ImageTranslateChannel::ITC_youdao;
    case ImageTranslateChannel::ITC_youdao:
        return channel = ImageTranslateChannel::ITC_baidu;
    }
    return channel;
}

ImageTranslateChannel operator++(ImageTranslateChannel& channel, int)
{
    ImageTranslateChannel old = channel;
    ++channel;
    return old;
}

void setAttrRecur(QDomElement &elem, QString strtagname, QString strattr, QString strattrval)
{
    // if it has the tagname then overwritte desired attribute
    if (elem.tagName().compare(strtagname) == 0)
        elem.setAttribute(strattr, strattrval);
    // loop all children
    for (int i = 0; i < elem.childNodes().count(); i++) {
        if (!elem.childNodes().at(i).isElement()) continue;
        QDomElement t = elem.childNodes().at(i).toElement();
        setAttrRecur(t, strtagname, strattr, strattrval);
    }
}

QIcon changedSVGColor(QString path, QColor color, QSize size)
{
    QFile file(path);
    file.open(QIODevice::ReadOnly);
    QByteArray baData = file.readAll();

    QDomDocument doc;
    doc.setContent(baData);
    QDomElement elem = doc.documentElement(); // const 和 值传递
    setAttrRecur(elem, "path", "fill", color.name());  // rect

    QSvgRenderer svgRenderer(doc.toByteArray());
    // create pixmap target (could be a QImage)
    // QPixmap pix(svgRenderer.defaultSize());
    QPixmap pix(svgRenderer.defaultSize().scaled(size.width(), size.height(), Qt::KeepAspectRatio));  // fix: 修改 svg 颜色后略有模糊
    pix.fill(Qt::transparent);
    // create painter to act over pixmap
    QPainter pixPainter(&pix);
    // use renderer to render over painter which paints on pixmap
    svgRenderer.render(&pixPainter);
    QIcon myicon(pix);
    return myicon;
}

void addSpacerLine(QGridLayout *layout, const Qt::Orientation &orie, const int &length, const int &row, const int &col)
{
    if (!layout) return;
    const int count = countItemsformLayout(layout, orie);
    if (orie == Qt::Horizontal) layout->addWidget(new VerSpacerLine(length), row, count, Qt::AlignVCenter);
    else if (orie == Qt::Vertical) layout->addWidget(new HorSpacerLine(length + 5), count, col, Qt::AlignHCenter);
}

void addSpacerLine(QBoxLayout *layout, const Qt::Orientation &orie, const int &length)
{
    if (!layout) return;
    const int& count = layout->count();
    if (orie == Qt::Horizontal) layout->addWidget(new VerSpacerLine(length), 0, Qt::AlignCenter);
    else if (orie == Qt::Vertical) layout->addWidget(new HorSpacerLine(length + 5), 0, Qt::AlignCenter);
}

int countItemsformLayout(const QGridLayout *layout, const Qt::Orientation &orie, const int &idx)
{
    int count = 0;
    if (orie == Qt::Horizontal) {  // Count the widgets in the idx's row
        int columns = layout->columnCount();
        for (int i = 0; i < columns; ++i) {
            if (layout->itemAtPosition(idx, i) != nullptr) count++;
        }
    } else if (orie == Qt::Vertical) {
        int rows = layout->rowCount();
        for (int i = 0; i < rows; ++i) {
            if (layout->itemAtPosition(i, idx) != nullptr) count++;
        }
    } else {
        qDebug() << "aligment is empty!";
    }

    qDebug() << "---->count:" <<  count;
    return count;
}



QButtonGroup* creatorAbsBtnsCtrl(const Qt::Orientation& orie, QPointer<AbsBtnsCtrl>& absBtnsCtrl, const QString& dir, const QStringList& items
                                 , const QStringList& defaultChecked, const bool& bLastAddSpacer, const bool exclusive)
{
    if (!absBtnsCtrl) absBtnsCtrl = new AbsBtnsCtrl(orie);

    QButtonGroup* group = new QButtonGroup(absBtnsCtrl);
    group->setExclusive(exclusive);
    for (int i = 0; i < items.size(); ++i) {
        XToolButton* btn = new XToolButton();
        btn->setStyleSheet(szIconBtnCSS);
        const QSize size = topBarIconSize();
        btn->setIconSize(size);
        btn->setFixedSize(size);
        btn->setObjectName(items.at(i));
        const QString& path = dir + items.at(i) + ".svg";
        btn->setIcon(QIcon(path));
        btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
        btn->setAutoRaise(true);
        btn->setCheckable(true);
        btn->setChecked(false);

        for (const auto& it : defaultChecked) {
            if (i == it.toInt()) {
                btn->setChecked(true);
                const QIcon icon(changedSVGColor(path, highlightColor(), btn->iconSize()));
                btn->setIcon(icon);
            }
        }

        group->addButton(btn, i);
        if (i == items.size() - 1) {
            absBtnsCtrl->addWidget(btn, bLastAddSpacer);
        } else {
            absBtnsCtrl->addWidget(btn, false);
        }

        QObject::connect(btn, &XToolButton::toggled, [btn]() {

            const QString path = ":/resources/icons/paint_tool_bar/paint_ctrl_btn/" + btn->objectName() + ".svg";
            const QIcon origIcon(path);
            const QIcon newIcon(changedSVGColor(path, highlightColor(), btn->iconSize()));
            btn->setIcon(btn->isChecked() ? newIcon : origIcon);
        });

    }

    return group;
}

void addSpacerItem(QHBoxLayout *layout, QWidget *w, const int &length)
{
    QSpacerItem *spacer = nullptr;
    spacer = new QSpacerItem(length, 1, QSizePolicy::Expanding, QSizePolicy::Minimum);
    layout->addSpacerItem(spacer);
}

// 默认返回主屏幕的缩放比
double dpiScale(const QScreen *scrn)
{
    double scal = scrn ? scrn->logicalDotsPerInch() / double(96) : 1;
    // qDebug() << "scrn:" << scrn << "DPIScale:" << scal;
    return scal;
}

QSize topBarIconSize()
{
    const auto scrn = qGuiApp->screenAt(QCursor::pos());
    const double scal = scrn ? dpiScale(scrn) : 1;
    const QSize size(ICON_SIZE * scal, ICON_SIZE * scal);
    return size;
}

bool isSupportOCR()
{
    bool ret = false;

#if defined(Q_OS_WIN)
    QString filePath = qGuiApp->applicationDirPath() + "/sunny_ocr.dll";
    QFileInfo fileInfo(filePath);
    ret = fileInfo.exists() && fileInfo.isFile();
#endif

    return ret;
}

QColor highlightColor(const double& alphaf)
{
    QColor color = QColor(CJ_GET_QSTR("interface.display.theme_color"));
    color.setAlphaF(alphaf);
    return color;
}

QString crosshairColor(const bool enable)
{
    const QColor& color = enable ? QColor(CJ_GET_QSTR("interface.crosshair")) : QColor("#0081FF");
    return color.name();
}

int borderWidth()
{
    return CJ_GET("interface.border_width").get<int>();
}

int crosshairWidth()
{
    return CJ_GET("interface.crosshair_width").get<int>();
}

bool acrylicEffectEnable()
{
    return CJ_GET("interface.acrylic_effect").get<bool>();
}

QString formatToFileName(const QString &name)
{
    auto fileName = name.trimmed();
    auto first = fileName.indexOf("$");
    auto second = fileName.lastIndexOf("$");
    auto nameTime = fileName.mid(first + 1, second - first - 1);
    auto finalyName = fileName.replace(first, second - first + 1, QDateTime::currentDateTime().toString(nameTime));

    return finalyName;
}


/*!
 * \brief paintBtnsExclusive
 * \param dlg btn 所在的父对象
 * \param dir btn 的 text 存储着 .svg 的文件名，而其前面的 资源前缀，则需要靠 dir 传递进来
 * \param btn [核心参数] 界面点击按下的某个 QToolButton
 * \param bSpik true-btn需要跳过统一逻辑，单独执行自己的逻辑修改 icon, false-全部都设置为回复默认; ret: true-有按钮处理选中按下  false-全部都没有按下
 * \see 通过自定义 paintBtns-Exclusive 规则，改变自生 icon 的颜色
 */
void paintBtnsExclusive(const QWidget *parent, const QString dir, const QToolButton *btn, const bool &bSpik)
{
    if (!parent || dir.isEmpty() || !btn) return;
    QList<QToolButton*> childButtons = parent->findChildren<QToolButton*>();
    for (auto& tb : childButtons) {

        // 仅传入进来的 btn 状态相反变化，而其余的都需要置为未选中状态
        if (tb->isCheckable()) {
            const QString path = dir + tb->text();
            const QIcon origIcon(path);
            const QIcon newIcon(changedSVGColor(path, highlightColor(), tb->iconSize()));

            if (bSpik && btn && btn == tb) {
                tb->setIcon(tb->isChecked() ? newIcon : origIcon);
            } else {
                tb->setChecked(false);
                tb->setIcon(QIcon(origIcon));
            }
        }
    }
}

void addSpacerLine(QHBoxLayout *layout, const int idx, const int &length)
{
    layout->insertWidget(idx, new VerLineWithSpace());
}

std::vector<ColorInfo> createColorList()
{
    return {
        { "#DF4187", "rose_pink", QObject::tr("Rose Pink") },
        { "#FF5D00", "bright_orange", QObject::tr("Bright Orange") },
        { "#F8CB00", "golden_yellow", QObject::tr("Golden Yellow") },
        { "#23C400", "lime_green", QObject::tr("Lime Green") },
        { "#00A48A", "teal", QObject::tr("Teal") },
        { "#0081FF", "sky_blue", QObject::tr("Sky Blue") },
        { "#3C02FF", "royal_blue", QObject::tr("Royal Blue") },
        { "#8C00D4", "purple", QObject::tr("Purple") },
        { "#4D4D4D", "dark_gray", QObject::tr("Dark Gray") }
    };
}

QString getSystemTheme()
{
#ifdef _WIN32
    // Windows 平台使用 QSettings 读取注册表
    QSettings settings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", QSettings::NativeFormat);
    int lightTheme = settings.value("AppsUseLightTheme", 1).toInt();  // 默认是亮色主题
    return lightTheme == 0 ? "dark" : "light";

#elif defined(__APPLE__)
    // macOS 使用 AppleScript 获取主题
    QProcess process;
    process.start("defaults read -g AppleInterfaceStyle");
    process.waitForFinished();
    QString output = process.readAll().trimmed();
    return output.isEmpty() ? "light" : "dark";

#elif defined(__linux__)
    // Linux 使用 gsettings 查询 GNOME 的主题
    QSettings settings("org.gnome.desktop.interface", QSettings::NativeFormat);
    QString theme = settings.value("gtk-theme").toString();
    if (theme.contains("dark", Qt::CaseInsensitive)) {
        return "dark";
    } else {
        return "light";
    }

#else
    return "unknown";
#endif
}

int findColorIndex(const std::vector<ColorInfo> &colors, const QString &hexCode)
{
    for (size_t i = 0; i < colors.size(); ++i) {
        if (colors[i].colorCode.toUpper() == hexCode.toUpper()) {
            return static_cast<int>(i);  // 返回找到的序号
        }
    }
    return -1;  // 如果没找到则返回 -1
}



