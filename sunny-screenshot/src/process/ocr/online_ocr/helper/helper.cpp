#include "helper.h"
#include <map>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>

// 使枚举支持自增操作(前缀自增运算符 ++channel)
BaiduOcrChannel& operator++(BaiduOcrChannel& channel)
{
    switch (channel)
    {
    case BaiduOcrChannel::BOC_high_precision_location:
        return channel = BaiduOcrChannel::BOC_standard_location;
    case BaiduOcrChannel::BOC_standard_location:
        return channel = BaiduOcrChannel::BOC_high_precision;
    case BaiduOcrChannel::BOC_high_precision:
        return channel = BaiduOcrChannel::BOC_standard;
    case BaiduOcrChannel::BOC_standard:
        return channel = BaiduOcrChannel::BOC_high_precision_location;
    }
    return channel; // 默认返回，虽然理论上不会到达这里
}

// 支持后缀自增运算符
BaiduOcrChannel operator++(BaiduOcrChannel& channel, int)
{
    BaiduOcrChannel old = channel;
    ++channel;
    return old;
}


std::vector<std::pair<QString, QString> > ListExtractText()
{
    // svg 名称必须和这个 first 保持一致
    static std::vector<std::pair<QString, QString>> vec = {
        {"tencent_cloud", QObject::tr("Tencent Cloud")},
        {"baidu_cloud", QObject::tr("Baidu Cloud")},
        {"offline_ocr", QObject::tr("Offline Local")}
    };
    return vec;
}

std::vector<std::pair<QString, QString> > ListImageTranslate()
{
    // svg 名称必须和这个 first 保持一致
    static std::vector<std::pair<QString, QString>> vec = {
        {"tencent_cloud", QObject::tr("Tencent Cloud")},
        {"baidu_cloud", QObject::tr("Baidu Cloud")},
        {"youdao_cloud", QObject::tr("Youdao Cloud")}
    };
    return vec;
}


// https://cloud.tencent.com/document/api/551/17232
std::vector<std::pair<QString, QString> > transListTenent(const bool source)
{
    static std::vector<std::pair<QString, QString>> vec = {
        {"zh", QObject::tr("Simplified Chinese")},       // 简体中文
        {"zh-TW", QObject::tr("Traditional Chinese")},   // 繁体中文
        {"en", QObject::tr("English")},                  // 英语
        {"ja", QObject::tr("Japanese")},                 // 日语
        {"ko", QObject::tr("Korean")},                   // 韩语
        {"ru", QObject::tr("Russian")},                  // 俄语
        {"fr", QObject::tr("French")},                   // 法语
        {"de", QObject::tr("German")},                   // 德语
        {"it", QObject::tr("Italian")},                  // 意大利语
        {"es", QObject::tr("Spanish")},                  // 西班牙语
        {"pt", QObject::tr("Portuguese")},               // 葡萄牙语
        {"ms", QObject::tr("Malay")},                    // 马来西亚语
        {"th", QObject::tr("Thai")},                     // 泰语
        {"vi", QObject::tr("Vietnamese")}                // 越南语
    };

    if (source) {  // 检查是否已经有 "auto"，如果没有就插入
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it == vec.end()) vec.insert(vec.begin(), {"auto", QObject::tr("Auto detect")});   // 自动识别（识别为一种语言） 插入在第一个位置
    } else {
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it != vec.end())  vec.erase(it);  // 删除找到的 "auto" 项
    }

    return vec;
}

// https://cloud.baidu.com/doc/MT/s/mki483xpu
std::vector<std::pair<QString, QString> > transListBaidu(const bool source)
{
    static std::vector<std::pair<QString, QString>> vec = {
        {"en", QObject::tr("English")},                  // 英语
        {"zh", QObject::tr("Simplified Chinese")},       // 简体中文
        {"jp", QObject::tr("Japanese")},                 // 日语
        {"kor", QObject::tr("Korean")},                  // 韩语
        {"pt", QObject::tr("Portuguese")},               // 葡萄牙语
        {"fra", QObject::tr("French")},                  // 法语
        {"de", QObject::tr("German")},                   // 德语
        {"it", QObject::tr("Italian")},                  // 意大利语
        {"spa", QObject::tr("Spanish")},                 // 西班牙语
        {"ru", QObject::tr("Russian")},                  // 俄语
        {"nl", QObject::tr("Dutch")},                    // 荷兰语 +  ： 基于 Tenent 对比，比它多的语言
        {"may", QObject::tr("Malay")},                   // 马来语 +
        {"dan", QObject::tr("Danish")},                  // 丹麦语 +
        {"swe", QObject::tr("Swedish")},                 // 瑞典语 +
        {"id", QObject::tr("Indonesian")},               // 印尼语 +
        {"pl", QObject::tr("Polish")},                   // 波兰语 +
        {"rom", QObject::tr("Romanian")},                // 罗马尼亚语 +
        {"tr", QObject::tr("Turkish")},                  // 土耳其语 +
        {"el", QObject::tr("Greek")},                    // 希腊语 +
        {"hu", QObject::tr("Hungarian")}                 // 匈牙利语 +
        // {"zh-TW", QObject::tr("Traditional Chinese")},   // 繁体中文 -   ： 基于 Tenent 对比，比它少的语言
        // {"ms", QObject::tr("Malay")},                    // 马来西亚语 -
        // {"th", QObject::tr("Thai")},                     // 泰语 -
        // {"vi", QObject::tr("Vietnamese")}};              // 越南语 -
    };

    if (source) {  // 检查是否已经有 "auto"，如果没有就插入
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it == vec.end()) vec.insert(vec.begin(), {"auto", QObject::tr("Auto detect")});   // 自动识别（识别为一种语言） 插入在第一个位置
    } else {
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it != vec.end())  vec.erase(it);  // 删除找到的 "auto" 项
    }

    return vec;
}

// https://ai.youdao.com/DOCSIRMA/html/trans/api/tpfy/index.html
std::vector<std::pair<QString, QString> > transListYoudao(const bool source)
{
    static std::vector<std::pair<QString, QString>> vec = {
        {"ar", QObject::tr("Arabic")},                      // 阿拉伯语
        {"de", QObject::tr("German")},                      // 德语
        {"en", QObject::tr("English")},                     // 英语
        {"es", QObject::tr("Spanish")},                     // 西班牙语
        {"fr", QObject::tr("French")},                      // 法语
        {"hi", QObject::tr("Hindi")},                       // 印地语
        {"id", QObject::tr("Indonesian")},                  // 印度尼西亚语
        {"it", QObject::tr("Italian")},                     // 意大利语
        {"ja", QObject::tr("Japanese")},                    // 日语
        {"ko", QObject::tr("Korean")},                      // 韩语
        {"nl", QObject::tr("Dutch")},                       // 荷兰语
        {"pt", QObject::tr("Portuguese")},                  // 葡萄牙语
        {"ru", QObject::tr("Russian")},                     // 俄语
        {"th", QObject::tr("Thai")},                        // 泰语
        {"vi", QObject::tr("Vietnamese")},                  // 越南语
        {"zh-CHS", QObject::tr("Simplified Chinese")},      // 简体中文
        {"zh-CHT", QObject::tr("Traditional Chinese")},     // 繁体中文
        {"af", QObject::tr("Afrikaans")},                   // 南非荷兰语
        {"az", QObject::tr("Azeerbaijani")},                // 阿塞拜疆语
        {"be", QObject::tr("Belarusian")},                  // 白俄罗斯语
        {"bg", QObject::tr("Bulgarian")},                   // 保加利亚语
        {"bn", QObject::tr("Bangla")},                      // 孟加拉语
        {"bs", QObject::tr("Bosnian (Latin)")},             // 波斯尼亚语
        {"ca", QObject::tr("Catalan")},                     // 加泰隆语
        {"ceb", QObject::tr("Cebuano")},                    // 宿务语
        {"co", QObject::tr("Corsican")},                    // 科西嘉语
        {"cs", QObject::tr("Czech")},                       // 捷克语
        {"cy", QObject::tr("Welsh")},                       // 威尔士语
        {"da", QObject::tr("Danish")},                      // 丹麦语
        {"el", QObject::tr("Greek")},                       // 希腊语
        {"eo", QObject::tr("Esperanto")},                   // 世界语
        {"et", QObject::tr("Estonian")},                    // 爱沙尼亚语
        {"eu", QObject::tr("Basque")},                      // 巴斯克语
        {"fa", QObject::tr("Persian")},                     // 波斯语
        {"fi", QObject::tr("Finnish")},                     // 芬兰语
        {"fy", QObject::tr("Frisian")},                     // 弗里西语
        {"ga", QObject::tr("Irish")},                       // 爱尔兰语
        {"gd", QObject::tr("Scots Gaelic")},                // 苏格兰盖尔语
        {"gl", QObject::tr("Galician")},                    // 加利西亚语
        {"gu", QObject::tr("Gujarati")},                    // 古吉拉特语
        {"ha", QObject::tr("Hausa")},                       // 豪萨语
        {"haw", QObject::tr("Hawaiian")},                   // 夏威夷语
        {"he", QObject::tr("Hebrew")},                      // 希伯来语
        {"hr", QObject::tr("Croatian")},                    // 克罗地亚语
        {"ht", QObject::tr("Haitian Creole")},              // 海地克里奥尔语
        {"hu", QObject::tr("Hungarian")},                   // 匈牙利语
        {"hy", QObject::tr("Armenian")},                    // 亚美尼亚语
        {"ig", QObject::tr("Igbo")},                        // 伊博语
        {"is", QObject::tr("Icelandic")},                   // 冰岛语
        {"jw", QObject::tr("Javanese")},                    // 爪哇语
        {"ka", QObject::tr("Georgian")},                    // 格鲁吉亚语
        {"kk", QObject::tr("Kazakh")},                      // 哈萨克语
        {"km", QObject::tr("Khmer")},                       // 高棉语
        {"kn", QObject::tr("Kannada")},                     // 卡纳达语
        {"ku", QObject::tr("Kurdish")},                     // 库尔德语
        {"ky", QObject::tr("Kyrgyz")},                      // 柯尔克孜语
        {"la", QObject::tr("Latin")},                       // 拉丁语
        {"lb", QObject::tr("Luxembourgish")},               // 卢森堡语
        {"lo", QObject::tr("Lao")},                         // 老挝语
        {"lt", QObject::tr("Lithuanian")},                  // 立陶宛语
        {"lv", QObject::tr("Latvian")},                     // 拉脱维亚语
        {"mg", QObject::tr("Malagasy")},                    // 马尔加什语
        {"mi", QObject::tr("Maori")},                       // 毛利语
        {"mk", QObject::tr("Macedonian")},                  // 马其顿语
        {"ml", QObject::tr("Malayalam")},                   // 马拉雅拉姆语
        {"mn", QObject::tr("Mongolian")},                   // 蒙古语
        {"mr", QObject::tr("Marathi")},                     // 马拉地语
        {"ms", QObject::tr("Malay")},                       // 马来语
        {"mt", QObject::tr("Maltese")},                     // 马耳他语
        {"my", QObject::tr("Myanmar (Burmese)")},           // 缅甸语
        {"ne", QObject::tr("Nepali")},                      // 尼泊尔语
        {"no", QObject::tr("Norwegian")},                   // 挪威语
        {"ny", QObject::tr("Nyanja (Chichewa)")},           // 齐切瓦语
        {"pa", QObject::tr("Punjabi")},                     // 旁遮普语
        {"pl", QObject::tr("Polish")},                      // 波兰语
        {"ps", QObject::tr("Pashto")},                      // 普什图语
        {"ro", QObject::tr("Romanian")},                    // 罗马尼亚语
        {"sd", QObject::tr("Sindhi")},                      // 信德语
        {"si", QObject::tr("Sinhala (Sinhalese)")},         // 僧伽罗语
        {"sk", QObject::tr("Slovak")},                      // 斯洛伐克语
        {"sl", QObject::tr("Slovenian")},                   // 斯洛文尼亚语
        {"sm", QObject::tr("Samoan")},                      // 萨摩亚语
        {"sn", QObject::tr("Shona")},                       // 修纳语
        {"so", QObject::tr("Somali")},                      // 索马里语
        {"sq", QObject::tr("Albanian")},                    // 阿尔巴尼亚语
        {"sr-Cyrl", QObject::tr("Serbian (Cyrillic)")},     // 塞尔维亚语(西里尔文)
        {"sr-Latn", QObject::tr("Serbian (Latin)")},        // 塞尔维亚语(拉丁文)
        {"st", QObject::tr("Sesotho")},                     // 塞索托语
        {"su", QObject::tr("Sundanese")},                   // 巽他语
        {"sv", QObject::tr("Swedish")},                     // 瑞典语
        {"sw", QObject::tr("Kiswahili")},                   // 斯瓦希里语
        {"ta", QObject::tr("Tamil")},                       // 泰米尔语
        {"te", QObject::tr("Telugu")},                      // 泰卢固语
        {"tg", QObject::tr("Tajik")},                       // 塔吉克语
        {"tl", QObject::tr("Filipino")},                    // 菲律宾语
        {"tr", QObject::tr("Turkish")},                     // 土耳其语
        {"uk", QObject::tr("Ukrainian")},                   // 乌克兰语
        {"ur", QObject::tr("Urdu")},                        // 乌尔都语
        {"uz", QObject::tr("Uzbek")},                       // 乌兹别克语
        {"xh", QObject::tr("Xhosa")},                       // 科萨语
        {"yi", QObject::tr("Yiddish")},                     // 意第绪语
        {"yo", QObject::tr("Yoruba")},                      // 约鲁巴语
        {"zu", QObject::tr("Zulu")},                        // 祖鲁语
    };

    if (source) {  // 检查是否已经有 "auto"，如果没有就插入
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it == vec.end()) vec.insert(vec.begin(), {"auto", QObject::tr("Auto detect")});   // 自动识别（识别为一种语言） 插入在第一个位置
    } else {
        auto it = std::find_if(vec.begin(), vec.end(), [](const std::pair<QString, QString>& p) { return p.first == "auto"; });
        if (it != vec.end())  vec.erase(it);  // 删除找到的 "auto" 项
    }

    return vec;
}

QString findKeyByValue(const std::vector<std::pair<QString, QString>> vec, const QString &value)
{
    for (const auto &pair : vec) {
        // qDebug() << "------>" << pair.first << pair.second;
        if (pair.first == value)  // 根据值查找对应的键
            return pair.second;
    }
    return QString();  // 如果未找到，返回空字符串
}

/*!
 * dir_in_img_original:      "C:/Users/Venn/AppData/Local/XMuli/Sunny/cache/Sunny/image/in_img_original"
 * dir_out_img_extract_text: "C:/Users/Venn/AppData/Local/XMuli/Sunny/cache/Sunny/image/out_img_extract_text"
 * dir_out_img_translate:    "C:/Users/Venn/AppData/Local/XMuli/Sunny/cache/Sunny/image/out_img_translate"
*/
QString getCacheFolder(const ImgCacheDir type)
{
    QString temp = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QString("/%1/image/").arg(XPROJECT_NAME);
    QString dir;
    QDir qdir;

    if (type == ImgCacheDir::ICD_all) {
        dir = temp + "in_img_original";
        qdir.setPath(dir);
        if (!qdir.exists()) qdir.mkpath(dir); // 创建目录及其父目录
        qDebug() << "dir_in_img_original:" << dir;

        dir = temp + "out_img_extract_text";
        qdir.setPath(dir);
        if (!qdir.exists()) qdir.mkpath(dir); // 创建目录及其父目录
        qDebug() << "dir_out_img_extract_text:" << dir;

        dir = temp + "out_img_translate";
        qdir.setPath(dir);
        if (!qdir.exists()) qdir.mkpath(dir); // 创建目录及其父目录
        qDebug() << "dir_out_img_translate:" << dir;

        return temp;  // 返回基础路径

    } else {

        if (type == ImgCacheDir::ICD_in_img_original) {
            dir = temp + "in_img_original";
            qDebug() << "dir_in_img_original:" << dir;
        } else if (type == ImgCacheDir::ICD_out_img_extract_text) {
            dir = temp + "out_img_extract_text";
            qDebug() << "dir_out_img_extract_text:" << dir;
        } else if (type == ImgCacheDir::ICD_out_img_translate) {
            dir = temp + "out_img_translate";
            qDebug() << "dir_out_img_translate:" << dir;
        }

        qdir.setPath(dir);
        if (!qdir.exists()) qdir.mkpath(dir); // 创建目录及其父目录

        return dir;
    }
}

QFont adjustFontSizeToFitRect(QPainter &pa, const QString &text, const QRect &rt, int maxFontSize)
{
    QFont font = pa.font();
    int fontSize = 1;

    while (fontSize < maxFontSize) {
        font.setPointSize(fontSize);
        pa.setFont(font);

        QFontMetrics fm(font);
        QRect textRect = fm.boundingRect(rt, Qt::AlignCenter, text);
        const int margin = 0;

        if (textRect.width() >= rt.width() - margin || textRect.height() >= rt.height() - margin) {
            // qDebug() << "textRect:" << textRect << fontSize << font;
            break;
        }

        fontSize++;
    }

    return font;
}
