#include "pinui.h"
#include "ui_pinui.h"

PinUI::PinUI(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PinUI)
{
    ui->setupUi(this);
    initUI();
}

PinUI::~PinUI()
{
    delete ui;
}

void PinUI::initUI()
{
    // setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    ui->pinDlg->setAutoFillBackground(true);
    ui->barDlg->setAutoFillBackground(true);
    resize(1200, 900);
}
