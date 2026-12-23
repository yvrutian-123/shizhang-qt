#pragma once

#include <QList>
#include <QString>

// 某个分类的消费金额（用于饼图、消费排行）
struct CategoryStat
{
    QString categoryName;
    double amount = 0.0;
};

// 某个月的收入 / 支出（用于趋势图）
struct TrendPoint
{
    QString yearMonth;
    double income = 0.0;
    double expense = 0.0;
};

// 统计页一次刷新所需的全部数据
struct MonthlyStatistics
{
    QString yearMonth;                    // 统计月份，格式 yyyy-MM
    double income = 0.0;                  // 本月收入
    double expense = 0.0;                 // 本月支出
    QList<CategoryStat> categoryExpenses; // 本月各分类支出（按金额降序）
    QList<TrendPoint> trend;              // 最近若干个月的收支趋势

    double balance() const { return income - expense; }
};
