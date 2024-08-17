#include "paddleocr.h"
#include <QDebug>
#include <QFileInfo>


PaddleOCR::PaddleOCR(QObject *parent)
    : QObject{parent}
    , m_hDll(qApp->applicationDirPath() + "/myocr.dll")
    , m_ocrFun(nullptr)
    , m_freePtrFun(nullptr)
{
    loadDll();
}

PaddleOCR::~PaddleOCR()
{
    freeDll();
}

const ordered_json PaddleOCR::ocrText(const QString &dir)
{
    ordered_json j;
    if (!m_ocrFun || !m_freePtrFun) return j;

    const bool bSingular = QFileInfo(dir).isFile() && QFileInfo(dir).exists();
    const char* result  = m_ocrFun(dir.toStdString().data(), bSingular);
    if (result) {
        j = ordered_json::parse(result);
        // qDebug().noquote() << "---------json: "<< QString::fromStdString(j.dump());

        m_freePtrFun(result);
    } else {
        qWarning() << "Failed to get JSON result.";
    }

    return j;
}

bool PaddleOCR::loadDll()
{
    if (!m_hDll.load()) {
        qDebug() << "加载 DLL 失败：" << m_hDll.errorString();
        return false;
    }

    m_ocrFun = reinterpret_cast<ImageOCR>(m_hDll.resolve("ImageOcrProcess"));
    m_freePtrFun = reinterpret_cast<FreePtr>(m_hDll.resolve("FreeReturnPtr"));
    if (!m_ocrFun) {
        qDebug() << "获取函数地址失败, m_ocrFun:" << m_ocrFun;
        return false;
    } else if (!m_freePtrFun) {
        qDebug() << "获取函数地址失败, m_freePtrFun:" << m_freePtrFun;
        return false;
    } else {
        return true;
    }
}

void PaddleOCR::freeDll()
{
    m_hDll.unload();   // 一样会崩溃， 操
}
