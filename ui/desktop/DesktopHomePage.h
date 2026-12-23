#pragma once

#include <QList>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"
#include "models/Statistics.h"
#include "ui/desktop/DesktopCharts.h"

class QLabel;
class QProgressBar;
class QVBoxLayout;

// 桌面端首页：KPI 概览 + 趋势图 + 分类占比 + 预算 + 月历 + 最近账单
class DesktopHomePage : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopHomePage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setOverview(const MonthlyStatistics &statistics);
    void setBudget(double budgetAmount, double usedAmount);
    void setRecentBills(const QList<Bill> &bills);
    void setMonthBills(const QList<Bill> &bills);

signals:
    void addRequested();
    void billsRequested();

private:
    QLabel *m_incomeLabel = nullptr;
    QLabel *m_expenseLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QLabel *m_budgetTotalLabel = nullptr;
    QLabel *m_budgetPercentLabel = nullptr;
    QLabel *m_budgetUsedLabel = nullptr;
    QLabel *m_dateLabel = nullptr;
    QProgressBar *m_budgetBar = nullptr;
    QVBoxLayout *m_legendLayout = nullptr;
    QVBoxLayout *m_recentLayout = nullptr;
    BarChart *m_trendChart = nullptr;
    DonutChart *m_donutChart = nullptr;
    MiniCalendar *m_calendar = nullptr;
    QList<Category> m_categories;
};
