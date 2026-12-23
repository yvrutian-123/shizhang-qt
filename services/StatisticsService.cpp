#include "services/StatisticsService.h"

#include <QDate>
#include <QHash>

#include <algorithm>

namespace {

// 把 yyyy-MM 解析为当月 1 号
QDate parseMonth(const QString &yearMonth)
{
    const QDate date = QDate::fromString(yearMonth + QStringLiteral("-01"), QStringLiteral("yyyy-MM-dd"));
    return date.isValid() ? date : QDate::currentDate();
}

} // namespace

double StatisticsService::monthlyIncome(const QList<Bill> &bills, const QString &yearMonth) const
{
    double total = 0.0;
    for (const Bill &bill : bills) {
        if (bill.type == BillType::Income && monthKey(bill.date) == yearMonth)
            total += bill.amount;
    }
    return total;
}

double StatisticsService::monthlyExpense(const QList<Bill> &bills, const QString &yearMonth) const
{
    double total = 0.0;
    for (const Bill &bill : bills) {
        if (bill.type == BillType::Expense && monthKey(bill.date) == yearMonth)
            total += bill.amount;
    }
    return total;
}

double StatisticsService::monthlyBalance(const QList<Bill> &bills, const QString &yearMonth) const
{
    return monthlyIncome(bills, yearMonth) - monthlyExpense(bills, yearMonth);
}

QList<CategoryStat> StatisticsService::categoryExpenses(const QList<Bill> &bills,
                                                        const QList<Category> &categories,
                                                        const QString &yearMonth) const
{
    // 先按分类 id 汇总，再转换为分类名称
    QHash<int, double> amountById;
    for (const Bill &bill : bills) {
        if (bill.type == BillType::Expense && monthKey(bill.date) == yearMonth)
            amountById[bill.categoryId] += bill.amount;
    }

    QHash<int, QString> nameById;
    for (const Category &category : categories)
        nameById.insert(category.id, category.name);

    QList<CategoryStat> result;
    for (auto it = amountById.cbegin(); it != amountById.cend(); ++it) {
        CategoryStat stat;
        stat.categoryName = nameById.value(it.key(), QStringLiteral("未分类"));
        stat.amount = it.value();
        result.append(stat);
    }

    std::sort(result.begin(), result.end(),
              [](const CategoryStat &lhs, const CategoryStat &rhs) { return lhs.amount > rhs.amount; });
    return result;
}

QList<TrendPoint> StatisticsService::monthlyTrend(const QList<Bill> &bills,
                                                  const QString &endYearMonth,
                                                  int monthCount) const
{
    QList<TrendPoint> points;
    const QDate endMonth = parseMonth(endYearMonth);

    for (int i = monthCount - 1; i >= 0; --i) {
        const QDate month = endMonth.addMonths(-i);
        const QString key = monthKey(month);

        TrendPoint point;
        point.yearMonth = key;
        point.income = monthlyIncome(bills, key);
        point.expense = monthlyExpense(bills, key);
        points.append(point);
    }
    return points;
}

MonthlyStatistics StatisticsService::monthlyStatistics(const QList<Bill> &bills,
                                                        const QList<Category> &categories,
                                                        const QString &yearMonth,
                                                        int trendMonths) const
{
    MonthlyStatistics statistics;
    statistics.yearMonth = yearMonth;
    statistics.income = monthlyIncome(bills, yearMonth);
    statistics.expense = monthlyExpense(bills, yearMonth);
    statistics.categoryExpenses = categoryExpenses(bills, categories, yearMonth);
    statistics.trend = monthlyTrend(bills, yearMonth, trendMonths);
    return statistics;
}
