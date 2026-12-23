#pragma once

#include <QList>

#include "models/Bill.h"
#include "models/Category.h"
#include "models/Statistics.h"

// 统计业务服务
// 当前阶段基于传入的账单列表进行内存计算；
// 当前基于传入的账单列表进行内存计算，不依赖任何外部存储。
class StatisticsService
{
public:
    // 某月总收入
    double monthlyIncome(const QList<Bill> &bills, const QString &yearMonth) const;
    // 某月总支出
    double monthlyExpense(const QList<Bill> &bills, const QString &yearMonth) const;
    // 某月结余（收入 - 支出）
    double monthlyBalance(const QList<Bill> &bills, const QString &yearMonth) const;
    // 某月各分类支出，按金额降序
    QList<CategoryStat> categoryExpenses(const QList<Bill> &bills,
                                         const QList<Category> &categories,
                                         const QString &yearMonth) const;
    // 截至 endYearMonth 的最近 monthCount 个月收支趋势
    QList<TrendPoint> monthlyTrend(const QList<Bill> &bills, const QString &endYearMonth,
                                   int monthCount) const;

    // 统计页一次性取数
    MonthlyStatistics monthlyStatistics(const QList<Bill> &bills,
                                        const QList<Category> &categories,
                                        const QString &yearMonth,
                                        int trendMonths = 6) const;
};
