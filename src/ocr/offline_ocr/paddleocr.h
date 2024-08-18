#ifndef PADDLEOCR_H
#define PADDLEOCR_H
#include <QApplication>
#include <QObject>
#include <QLibrary>
#include "json.hpp"
using ordered_json = nlohmann::ordered_json;

typedef const char* (*ImageOCR)(const char* image_dir, const bool bSingular);
typedef const char* (*ImageOCRArgs)(const bool& bSingular, int argc, char** argv);
typedef void (*FreePtr)(const char* p);

class PaddleOCR : public QObject
{
    Q_OBJECT
public:
    explicit PaddleOCR(QObject *parent = nullptr);
    virtual ~PaddleOCR();

    const ordered_json ocrText(const QString& dir = qApp->applicationDirPath() + "/imgs");
    const ordered_json ocrTextArgs(const QString &dir, int argc, char** argv);

private:
    bool loadDll();
    void freeDll();


private:
    QLibrary      m_hDll;
    ImageOCR      m_ocrFun;
    ImageOCRArgs  m_ocrFunArgs;
    FreePtr       m_freePtrFun;
};

#endif // PADDLEOCR_H
