#ifndef TEST_H
#define TEST_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QDebug>
#include <cstring>  // for std::strlen


void printMemory(const char* data, size_t size);   // 定义输出内存内容的函数
void printArgvHex(int argc, char** argv);          // 定义打印argv内容及其内存的函数


#endif // TEST_H
