#include <iostream>
#include <windows.h>
#include <string>
#include <QApplication>
#include "ui/main/mainwin.h"
#include "ui/setting/settingui.h"
#include "ui/tray/tray.h"
#include "communication.h"
#include "configjson.h"

#pragma pack(push, 1)  // 强制1字节对齐
struct OCRResult
{
    std::vector<std::vector<std::vector<std::vector<int>>>> boxes; // Detection boxes   共2张图/第1张有2条识别信息/每条识别信息有指定的的原始数据
    std::vector<std::vector<std::string>> text_results; // Recognized text
    std::vector<std::vector<float>> rec_scores; // Recognition scores
    std::vector<std::vector<int>> cls_labels; // Classification labels
    std::vector<std::vector<float>> cls_scores; // Classification scores
    std::vector<std::string> path;
    int num_images;
};

#pragma pack(pop)  // 恢复默认对齐


typedef int (*AddFunction)(int, int);
typedef OCRResult* (*OCRFunction)(const char* image_dir);
typedef void (*FreeOCRFunction)(OCRResult* result);

void printOCRResult(const OCRResult* result)
{
    if (!result)
    {
        qDebug() << "OCRResult is null";
        return;
    }

    qDebug() << "OCRResult contains" << result->num_images << "images:";

    for (int i = 0; i < result->num_images; ++i)
    {
        qDebug() << "Image" << i + 1 << ":";
        const auto& path = result->path[i];
        const auto& texts = result->text_results[i];
        const auto& scores = result->rec_scores[i];
        const auto& boxes = result->boxes[i];
        const auto& cls_labels = result->cls_labels[i];
        const auto& cls_scores = result->cls_scores[i];


        qDebug() << "  path" << ":" << QString::fromStdString(path);
        qDebug() << "-@----->" << texts.size() << "  "  << boxes.size() << "  "  << cls_labels.size();
        for (size_t j = 0; j < texts.size(); ++j)
        {
            qDebug() << "  Text result" << j + 1 << ":" << QString::fromStdString(texts[j]);
            if (j < scores.size()) qDebug() << "  Recognition score:" << scores[j];

            qDebug() << "  Detection box" << j + 1 << ":";
            for (const auto& box : boxes[j]) qDebug() << "    Box point:" << QString::fromStdString("[") + QString::number(box[0]) + "," + QString::number(box[1]) + "]";

            qDebug() << "  Classification label" << j + 1 << ":" << cls_labels[j];
            if (j < cls_scores.size()) qDebug() << "  Classification score:" << cls_scores[j];
        }


    }
}

const char* ocr_image(const QString& img_path = "")
{
    std::wstring dll_path = L"D:/projects/myapp-template/bin/myocr.dll";
    HINSTANCE hDll = LoadLibraryW(dll_path.c_str());
    if (!hDll)
    {
        qDebug() << "加载 DLL 失败";
        return nullptr;
    }

    AddFunction add = reinterpret_cast<AddFunction>(GetProcAddress(hDll, "add"));
    OCRFunction ocr = reinterpret_cast<OCRFunction>(GetProcAddress(hDll, "ImageProcess"));
    FreeOCRFunction freeOcr = reinterpret_cast<FreeOCRFunction>(GetProcAddress(hDll, "FreeOCRResult"));

    if (!add || !ocr || !freeOcr)
    {
        qDebug() << "获取函数地址失败";
        FreeLibrary(hDll);
        return nullptr;
    }

    const char* dir = "D:/projects/myapp-template/bin/imgs";
    OCRResult* result = ocr(dir);

    qDebug() << "-------------EXE--->" << result << result->num_images;

    printOCRResult(result);

    if (result)
    {
        freeOcr(result);
    }
    else
    {
        qDebug() << "OCR 处理失败或没有结果。";
    }

    int sum = add(1, 2);
    qDebug() << "加法结果:" << sum;

    FreeLibrary(hDll);
    return "result";
}
int main(int argc, char *argv[])
{
    QTextStream out(stdout);
    out.setCodec("UTF-8"); // Ensure QTextStream uses UTF-8 encoding

    QApplication a(argc, argv);

    ocr_image("");

    return a.exec();
}
