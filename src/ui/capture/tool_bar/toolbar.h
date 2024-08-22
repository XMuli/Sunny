#ifndef TOOLBAR_H
#define TOOLBAR_H

#include <QWidget>
#include <QObject>
#include <QList>
#include <QDomElement>
#include <QString>
#include <QToolButton>
#include <QGridLayout>
#include <QPointer>
#include <QScreen>
#include <QGuiApplication>

namespace Ui {
class ToolBar;
class TopBar;
class BottomBar;
}


class ToolBar : public QWidget
{
    Q_OBJECT

public:
    explicit ToolBar(QWidget *parent = nullptr);
    ~ToolBar();

private:
    void initUI();
    void paintBtnsExclusive(const QToolButton* btn = nullptr, const bool& bSpik = true);

public slots:
    void onTopBtn();

private:
    Ui::ToolBar    *ui;
    Ui::TopBar     *ui_top_bar;
    Ui::BottomBar  *ui_bottom_bar;
};


#endif // TOOLBAR_H
