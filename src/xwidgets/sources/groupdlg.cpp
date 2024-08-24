#include "groupdlg.h"
#include <QList>
#include <QToolButton>
#include <QDebug>
#include "../../ui/capture/helper/paintbarhelper.h"

GroupDlg::GroupDlg(QWidget *parent)
    : QWidget{parent}
    , m_group(new QButtonGroup(this))
{
}

void GroupDlg::setExclusive(bool b)
{
    m_group->setExclusive(b);
    QList<QToolButton*> list = findChildren<QToolButton*>();
    bool isFirst = true;
    int idx = 1;
    for (auto& it : list) {
        m_group->addButton(it, idx++);
        it->setCheckable(true);
        it->setChecked(isFirst);
        if (isFirst) it->setIcon(QIcon(changedSVGColor(":/images/bottom_top/" + it->text(), highlightColor(), it->iconSize())));
        isFirst = false;
    }

    connect(m_group, QOverload<QAbstractButton*>::of(&QButtonGroup::buttonReleased), this, [this](QAbstractButton* button){
        QToolButton* tb = qobject_cast<QToolButton*>(button);
        paintBtnsExclusive(this, ":/images/bottom_top/", tb, true);

        qDebug() << "tb:" << tb << "isCheckable:" << tb->isCheckable() << "" << tb->isChecked() << "text:" << button->text();
        emit idToggled(m_group->id(button), button->isChecked());
    });
}

void GroupDlg::onlyTextEditDlg()
{
    m_group->setExclusive(false);
    QList<QToolButton*> list = findChildren<QToolButton*>();
    qDebug() << "it:" << list;

    int idx = 1;
    for (QToolButton* it : list) {
        m_group->addButton(it, idx++);
        it->setCheckable(true);
        it->setChecked(false);

        connect(it, &QToolButton::clicked, this, [it, this](bool checked){
            const QString path = ":/images/bottom_top/" + it->text();
            QIcon origIcon(path);
            QIcon newIcon(changedSVGColor(path, highlightColor(), it->iconSize()));
            it->setIcon(checked ? newIcon : origIcon);
            emit idToggled(m_group->id(it), it->isChecked());
            qDebug() << "it:" << it << "isCheckable:" << it->isCheckable() << "" << it->isChecked() << "text:" << it->text();
        });
    }
}
