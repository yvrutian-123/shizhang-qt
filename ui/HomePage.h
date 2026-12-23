#pragma once

#include <QList>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"
#include "models/Statistics.h"

class QLabel;
class QProgressBar;
class QVBoxLayout;

// 首页：欢迎信息、本月概览、预算进度、最近账单、快捷记账
class HomePage : public QWidget
{
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setOverview(const MonthlyStatistics &statistics);
    void setBudget(double budgetAmount, double usedAmount);
    void setRecentBills(const QList<Bill> &bills);

signals:
    void quickAddRequested();  // 点击「记一笔」
    void billsRequested();     // 点击「查看全部」

private:
    void rebuildRecentBills(const QList<Bill> &bills);

    QList<Category> m_categories;

    QLabel *m_greetingLabel = nullptr;
    QLabel *m_dateLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QLabel *m_incomeLabel = nullptr;
    QLabel *m_expenseLabel = nullptr;
    QLabel *m_budgetTotalLabel = nullptr;
    QLabel *m_budgetUsedLabel = nullptr;
    QLabel *m_budgetPercentLabel = nullptr;
    QProgressBar *m_budgetBar = nullptr;
    QVBoxLayout *m_recentLayout = nullptr;
};
