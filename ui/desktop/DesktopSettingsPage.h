#pragma once

#include <QList>
#include <QWidget>

#include "models/Category.h"

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QVBoxLayout;

// 桌面端「我的」：预算管理、分类总览、深色模式、软件介绍
class DesktopSettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopSettingsPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setBudgetAmount(double amount);
    void setDarkMode(bool enabled);

signals:
    void budgetChanged(double amount);
    void darkModeToggled(bool enabled);

private:
    void buildUi();
    void rebuildCategoryChips();

    QList<Category> m_categories;
    QLabel *m_budgetValueLabel = nullptr;
    QDoubleSpinBox *m_budgetSpin = nullptr;
    QCheckBox *m_darkSwitch = nullptr;
    QVBoxLayout *m_expenseChips = nullptr;
    QVBoxLayout *m_incomeChips = nullptr;
};
