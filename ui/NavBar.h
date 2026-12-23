#pragma once

#include <QFrame>
#include <QIcon>
#include <QList>

class QButtonGroup;
class QToolButton;

// 底部导航栏：图标 + 文字，当前选中项使用主色高亮
class NavBar : public QFrame
{
    Q_OBJECT
public:
    explicit NavBar(QWidget *parent = nullptr);

    void setCurrentIndex(int index);
    int currentIndex() const;

signals:
    // 用户点击导航项时发出（0 首页 / 1 记账 / 2 账单 / 3 统计 / 4 我的）
    void currentChanged(int index);

private:
    void updateIcons();

    QButtonGroup *m_group = nullptr;
    QList<QToolButton *> m_buttons;
    QList<QIcon> m_normalIcons;
    QList<QIcon> m_activeIcons;
};
