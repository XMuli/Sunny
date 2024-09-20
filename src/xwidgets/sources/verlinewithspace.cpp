#include "verlinewithspace.h"
#include <QHBoxLayout>
#include "verspacerline.h"
#include "../../ui/capture/helper/paintbarhelper.h"

VerLineWithSpace::VerLineWithSpace(QWidget *parent)
    : QWidget{parent}
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setMargin(0);
    layout->setSpacing(0);

    const QSize& size = topBarIconSize();
    const int space = 4;
    layout->addSpacing(space);
    layout->addWidget(new VerSpacerLine(size.height() / 2.0));
    layout->addSpacing(space);
}
