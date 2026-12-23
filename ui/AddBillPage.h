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

// 记账页：金额、分类、日期、备注的录入与基础校验
// 保存成功后只发出 billSaved() 信号，由 MainWindow 统一交给业务层处理
class AddBillPage : public QWidget
{
    Q_OBJECT
public:
    explicit AddBillPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void resetForm();

signals:
    void billSaved(const Bill &bill);

private:
    void buildUi();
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
