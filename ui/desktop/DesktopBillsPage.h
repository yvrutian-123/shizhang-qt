#pragma once

#include <QDate>
#include <QList>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

// 桌面端账单页：月份 / 收支 / 分类 / 关键词筛选 + 表格列表
class DesktopBillsPage : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopBillsPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setBills(const QList<Bill> &bills);

    QString currentMonth() const;
    int currentTypeFilter() const;
    int currentCategoryFilter() const;
    QString currentKeyword() const;

signals:
    void filtersChanged();
    void billDetailRequested(int billId);
    void billEditRequested(int billId);
    void billDeleteRequested(int billId);

private:
    void shiftMonth(int delta);
    void updateMonthLabel();
    void refillCategoryCombo();

    QList<Category> m_categories;
    QList<Bill> m_bills;
    QDate m_month = QDate::currentDate();

    QLabel *m_monthLabel = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QTableWidget *m_table = nullptr;
};
