#ifndef GROUPDLG_H
#define GROUPDLG_H

#include <QWidget>
#include <QButtonGroup>
#include <QAbstractButton>

class GroupDlg : public QWidget
{
    Q_OBJECT
public:
    explicit GroupDlg(QWidget *parent = nullptr);
    void setExclusive(bool b = true);
    void onlyTextEditDlg();  // 例外，文字编辑框不是互斥效果

signals:
    void idToggled(int id, bool checked);

private:
    QButtonGroup* m_group;
};

#endif // GROUPDLG_H
