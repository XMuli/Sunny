#include "test.h"


void printMemory(const char *data, size_t size)
{
    QDebug dbg = QDebug(QtDebugMsg);
    dbg << "Memory content in hexadecimal:";

    for (size_t i = 0; i < size; ++i) {
        dbg.noquote() << QString::asprintf("%02x", static_cast<unsigned char>(data[i]));
        if ((i + 1) % 16 == 0) dbg << "";  // 每16字节换行
    }
    dbg << "";  // 最后一行结束后换行
}

void printArgvHex(int argc, char **argv)
{
    for (int i = 0; i < argc; ++i) {
        qDebug() << "argv[" << i << "] content:" << argv[i];
        printMemory(argv[i], std::strlen(argv[i]));
    }

    qDebug() << "\n";
}
