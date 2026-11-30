#include "mydebugui.h"
#include "ui_mydebugui.h"

MyDebugUI::MyDebugUI(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MyDebugUI)
{
    ui->setupUi(this);

    resize(1200, 900);
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);  // | Qt::WindowStaysOnTopHint
}

MyDebugUI::~MyDebugUI()
{
    delete ui;
}
