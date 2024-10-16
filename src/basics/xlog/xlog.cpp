// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2023-2024 XMuli
// SPDX-GitHub: https://github.com/XMuli/Sunny
// SPDX-Author: XMuli <xmulitech@gmail.com>

#include "xlog.h"
#include <QDateTime>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QApplication>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>
#include <QStandardPaths>
#include "easylogging++.h"

void easylogingppMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
   //    const char* file = context.file ? context.file : "unknown";
   //    const char* function = context.function ? context.function : "unknown";
   switch (type) {
   case QtDebugMsg: {
       LOG(DEBUG) << msg;  // DEBUG  INFO TRACE VERBOSE
       break;
   } case QtInfoMsg: {
       LOG(INFO) << msg;
       break;
   } case QtWarningMsg: {
       LOG(WARNING) << msg;
       break;
   } case QtCriticalMsg: {
       LOG(ERROR) << msg;
       break;
   } case QtFatalMsg: {
       LOG(FATAL) << msg;
       break;
   } default:
       break;
   }
}

// 自定义的 qDebug、 QWaring 等输出，在 main() 的前面添加 qInstallMessageHandler(customQtMessageHandler);
void customQtMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    static QMutex mutex;
    QMutexLocker locker(&mutex);

    QString msgType("");
    switch (type) {
    case QtDebugMsg: {
        msgType = "Debug";
        break;
    } case QtInfoMsg: {
        msgType = "Info";
        break;
    } case QtWarningMsg: {
        msgType = "Warning";
        break;
    } case QtCriticalMsg: {
        msgType = "Critical";
        break;
    } case QtFatalMsg: {
        msgType = "Fatal";
        break;
    } default:
        break;
    }

    // 设置输出信息格式
    const QString& time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ssss");


#ifdef LOG_MORE_INFO_DEVELOP
    QString logMsg = QString("[%1] [%2] [%3] File: %4  Line: %5 Function: %6\n")
                         .arg(time).arg(msgType).arg(msg.toLocal8Bit().constData()).arg(context.file).arg(context.line).arg(context.function);
#else
    QString logMsg = QString("[%1] [%2] %3\n")
                         .arg(time).arg(msgType).arg(msg.toLocal8Bit().constData());
#endif

    if (logMsg.isEmpty()) return;
    const QString appDir = qApp->applicationDirPath();

    QDir dir(appDir);
    if (!dir.exists()) dir.mkdir(appDir);
    QFile file(appDir + "/Sunny.log");
    if (!file.open(QIODevice::ReadWrite | QIODevice::Append)) {  // 输出信息至文件中（读写、追加形式）
        file.close();
        return;
    }

    QTextStream stream(&file);
    stream << logMsg;
    file.flush();
    file.close();
}




void setEasyloggingppConfig()
{
    // qSetMessagePattern("[%{type}] [%{file} %{line}] %{message} ");
    // https://blog.csdn.net/weixin_44843481/article/details/132025906

    // el::Configurations conf(QString(qApp->applicationDirPath() + "/log.conf").toStdString());
    // el::Loggers::reconfigureLogger("default", conf);                 // 为单独一个级别的Logger配置
    // el::Loggers::reconfigureAllLoggers(conf);                        // 为全部的Logger配置

    // 获取系统推荐的日志生成路径
    // Windows：C:\Users\<Username>\AppData\Roaming\<Organization>\<AppName>
    // macOS：/Users/<Username>/Library/Application Support/<AppName>
    // Linux：/home/<Username>/.local/share/<AppName>

    // 设置Easylogging++的配置
    QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    // 如果目录不存在，则创建目录
    QDir dir(logDir);
    if (!dir.exists()) {
        dir.mkpath(logDir);
    }

    // 设置Easylogging++的配置
    el::Configurations conf;

    // 设置全局配置
    conf.set(el::Level::Global, el::ConfigurationType::Format, "%datetime %msg");
    conf.set(el::Level::Global, el::ConfigurationType::Filename, logDir.toStdString() + "/%datetime.log");
    conf.set(el::Level::Global, el::ConfigurationType::Enabled, "true");
    conf.set(el::Level::Global, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Global, el::ConfigurationType::ToStandardOutput, "true");
    conf.set(el::Level::Global, el::ConfigurationType::SubsecondPrecision, "4");
    conf.set(el::Level::Global, el::ConfigurationType::PerformanceTracking, "true");
    conf.set(el::Level::Global, el::ConfigurationType::MaxLogFileSize, "2097152");
    conf.set(el::Level::Global, el::ConfigurationType::LogFlushThreshold, "100");

    // 设置每个级别的格式和输出目标
    conf.set(el::Level::Trace, el::ConfigurationType::Format, "[%datetime %level %fbase %line] %msg");
    conf.set(el::Level::Trace, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Trace, el::ConfigurationType::ToStandardOutput, "true");

    conf.set(el::Level::Debug, el::ConfigurationType::Format, "[%datetime %level] %msg");
    conf.set(el::Level::Debug, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Debug, el::ConfigurationType::ToStandardOutput, "true");

    conf.set(el::Level::Info, el::ConfigurationType::Format, "[%datetime %level] %msg");
    conf.set(el::Level::Info, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Info, el::ConfigurationType::ToStandardOutput, "true");

    conf.set(el::Level::Error, el::ConfigurationType::Format, "[%datetime %level] %msg");
    conf.set(el::Level::Error, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Error, el::ConfigurationType::ToStandardOutput, "true");

    conf.set(el::Level::Warning, el::ConfigurationType::Format, "[%datetime %level] %msg");
    conf.set(el::Level::Warning, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Warning, el::ConfigurationType::ToStandardOutput, "true");

    conf.set(el::Level::Fatal, el::ConfigurationType::Format, "[%datetime %level] %msg");
    conf.set(el::Level::Fatal, el::ConfigurationType::ToFile, "true");
    conf.set(el::Level::Fatal, el::ConfigurationType::ToStandardOutput, "true");

    // 将配置应用于默认Logger
    el::Loggers::setDefaultConfigurations(conf, true);

    // 将配置应用于所有Logger
    el::Loggers::reconfigureAllLoggers(conf);

    // 添加其他配置标志
    el::Loggers::addFlag(el::LoggingFlag::AutoSpacing);              // 自动添加空格
    el::Loggers::addFlag(el::LoggingFlag::StrictLogFileSizeCheck);   // 日志文件轮转
    el::Loggers::addFlag(el::LoggingFlag::ColoredTerminalOutput);    // 如果终端支持，终端输出将是彩色

#ifdef QT_DEBUG
    el::Loggers::addFlag(el::LoggingFlag::ImmediateFlush);           // 使用每个日志条目刷新日志（性能敏感）-默认情况下禁用
#endif

    qDebug() << "easylogging++ log dir:" << logDir;
}

