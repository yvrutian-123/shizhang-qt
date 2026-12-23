#pragma once

#include <QList>
#include <QWidget>

#include "models/Category.h"

class QCheckBox;
class QLabel;

// 我的页：个人信息、预算管理、分类管理、深色模式、软件介绍
// 本阶段只搭建入口与交互；预算 / 分类的增删改留待后续版本实现。
class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setBudgetAmount(double amount);
    void setDarkMode(bool enabled);

signals:
    void budgetChanged(double amount);
    void darkModeToggled(bool enabled);

private:
    void buildUi();
    void showBudgetDialog();
    void showCategoryDialog();
    void showAboutDialog();

    QList<Category> m_categories;
    double m_budgetAmount = 0.0;
    QLabel *m_budgetValueLabel = nullptr;
    QCheckBox *m_darkSwitch = nullptr;
};
