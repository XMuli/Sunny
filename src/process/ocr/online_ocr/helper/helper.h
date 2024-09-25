#ifndef HELPER_H
#define HELPER_H

#include <map>
#include <vector>
#include <QObject>
#include <QVector>

enum class BaiduOcrChannel
{
    BOC_high_precision_location,       // 通用文字识别（高精度含位置版）     500 次/month
    BOC_standard_location,             // 通用文字识别（标准含位置版）      1000 次/month
    BOC_high_precision,                // 通用文字识别（高精度版）         1000 次/month
    BOC_standard,                      // 通用文字识别（标准版）           1000 次/month
};
Q_DECLARE_METATYPE(BaiduOcrChannel)                     // 可以被 QVariant 类型存储
BaiduOcrChannel& operator++(BaiduOcrChannel& channel);      // 使枚举支持自增操作(前缀自增运算符 ++channel)
BaiduOcrChannel operator++(BaiduOcrChannel& channel, int);  // 支持后缀自增运算符

struct Trans_Tenent
{
    QString source;
    QString target;
    QString source_name;  // 翻译名
    QString target_name;  // 翻译名
    Trans_Tenent() {}
};

std::vector<std::pair<QString, QString>> ListExtractText();
std::vector<std::pair<QString, QString>> ListImageTranslate();

// 输出对应的支持语言清单
std::vector<std::pair<QString, QString> > transListTenent(const bool source);
std::vector<std::pair<QString, QString> > transListBaidu(const bool source);
std::vector<std::pair<QString, QString> > transListYoudao(const bool source);
QString findKeyByValue(const std::vector<std::pair<QString, QString>> vec, const QString &value);


#endif // HELPER_H
