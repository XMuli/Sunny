#include "xocrwidget.h"
#include "ui_xocrwidget.h"
#include <QShortcut>
#include <QDebug>
#include "communication.h"

XOcrWidget::XOcrWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::XOcrWidget)
{
    ui->setupUi(this);

    // 设置Splitter的大小比例
    const auto& width =  rect().width() - ui->horizontalLayout->margin() * 2; // ui->splitter->width();
    QList<int> sizes;
    const int& left = 100; //CJ_GET("advanced.non_ui_user_experience.ocr_splitter_left").get<int>();
    const int& right = 100; //CJ_GET("advanced.non_ui_user_experience.ocr_splitter_right").get<int>();
    const int all = left + right;
    sizes <<  width * double(1.0 * left/all) << width * double(1.0 * right/all);
    ui->splitter->setSizes(sizes);

    //    ui->splitter->setStretchFactor(0, 1);
    // new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_Plus),  this, [this](){onZoomIn();});
    // new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_Equal),  this, [this](){onZoomIn();});
    // new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_Underscore),  this, [this](){onZoomOut();});
    // new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_Minus),  this, [this](){onZoomOut();});          // QKeySequence::ZoomIn  ZoomOut
    // new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_N),  this, [this](){onNormalSize();});

    connect(ui->Image, &ImageView::sigPaddleOCRFinish, this, &XOcrWidget::onPaddleOCRFinish);
}

XOcrWidget::~XOcrWidget()
{
    delete ui;
}

void XOcrWidget::setLeftPixmap(const QPixmap &pix)
{
    if (pix.isNull()) return;
    ui->Image->setPixmap(pix);
}

void XOcrWidget::setRightText(const QString &text)
{
    if (text.isEmpty()) return;
    ui->textEdit->setText(text);
}

void XOcrWidget::appendRightText(const QString &text)
{
    // ui->textEdit->append(text);
    ui->textEdit->insertPlainText(text);
}

void XOcrWidget::on_splitter_splitterMoved(int pos, int index)
{
    Q_UNUSED(pos);
    Q_UNUSED(index);

    const auto& splitter = ui->splitter;
    QList<int> sizes = splitter->sizes();

    int left = 3;
    int right = 1;
    if (sizes.count() == 2) {
        left = sizes[0];
        right = sizes[1];
    }

    // CJ_SET("advanced.non_ui_user_experience.ocr_splitter_left", left);
    // CJ_SET("advanced.non_ui_user_experience.ocr_splitter_right", right);
}

void XOcrWidget::onPaddleOCRFinish(ordered_json j)
{
    // qDebug().noquote() << "---------json: "<< QString::fromStdString(j.dump(4));
    setRightText(paddleOCRJsonFormat(j));
}

QString XOcrWidget::paddleOCRJsonFormat(ordered_json &j) {
    QString result;
    int line_threshold = 5; // 误差阈值

    for (const auto& image : j["images"]) {
        // 添加图片的 index 和 path 信息
        int index = image["index"];
        QString path = QString::fromStdString(image["path"]);
        result.append(QString("Index: %1\nPath: %2\n").arg(index).arg(path));

        std::vector<QString> lines;
        std::vector<int> last_y_positions;

        for (const auto& text_result : image["text_results"]) {
            QString text = QString::fromStdString(text_result["text"]).trimmed();

            // 跳过 text 为空的对象
            if (text.isEmpty())
                continue;

            int y_bottom = text_result["detection_box"][2]["y"]; // 获取检测框的底部 y 坐标

            // 查找是否有位于同一水平线的行
            bool found_line = false;
            for (size_t i = 0; i < last_y_positions.size(); ++i) {
                if (std::abs(y_bottom - last_y_positions[i]) <= line_threshold) {
                    lines[i].append(" " + text); // 同一行添加空格
                    last_y_positions[i] = y_bottom; // 更新 y 位置
                    found_line = true;
                    break;
                }
            }

            // 如果未找到同一水平线上的行，则创建新行
            if (!found_line) {
                lines.push_back(text);
                last_y_positions.push_back(y_bottom);
            }
        }

        // 将所有行合并为最终结果
        for (const auto& line : lines) {
            result.append(line + "\n");
        }

        // 添加分隔线
        result.append("\n--------------------\n");
    }

    return result.trimmed(); // 移除结果末尾的多余换行符
}
