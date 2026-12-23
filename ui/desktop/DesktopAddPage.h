#pragma once

#include <QList>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"

class QButtonGroup;
class QDateEdit;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;

// 桌面端记账页：左侧表单卡片 + 右侧填写提示
class DesktopAddPage : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopAddPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void resetForm();

signals:
    void billSaved(const Bill &bill);

private:
    void rebuildCategoryButtons();
    void save();
    void showError(const QString &message);

    QList<Category> m_categories;
    BillType m_type = BillType::Expense;

    QButtonGroup *m_typeGroup = nullptr;
    QButtonGroup *m_categoryGroup = nullptr;
    QGridLayout *m_categoryLayout = nullptr;
    QLineEdit *m_amountEdit = nullptr;
    QDateEdit *m_dateEdit = nullptr;
    QLineEdit *m_noteEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
    QList<QPushButton *> m_categoryButtons;
};
