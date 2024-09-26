#ifndef OCRUI_H
#define OCRUI_H

#include <QMainWindow>
#include <QResizeEvent>
#include "json.hpp"
using ordered_json = nlohmann::ordered_json;

namespace Ui {
class OcrUI;
}

class OcrUI : public QMainWindow
{
    Q_OBJECT

public:
    explicit OcrUI(QWidget *parent = nullptr);
    ~OcrUI();

    void setLeftPixmap(const QPixmap& pix, const bool extractText);
    void setRightText(const QString& text);
    void appendRightText(const QString& text);

private slots:
    void on_splitter_splitterMoved(int pos, int index);
    void onPaddleOCRFinish(ordered_json j);
    void onEditEnable(bool enable);

    void onOcrFinished(const QString& text, const QString& path); // OCR Text 保存成功

private:
    QString paddleOCRJsonFormat(ordered_json& j);

protected:
    void resizeEvent(QResizeEvent *e) override;
    void closeEvent(QCloseEvent *e) override;

private:
    Ui::OcrUI *ui;
};

#endif // OCRUI_H
