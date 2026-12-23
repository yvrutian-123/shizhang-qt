#include "services/BudgetService.h"

#include "database/BudgetDao.h"

Budget BudgetService::budgetOfMonth(const QString &yearMonth) const
{
    return BudgetDao().findByMonth(yearMonth);
}

bool BudgetService::saveBudget(Budget &budget, QString *errorMessage)
{
    if (!budget.isValid()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("预算数据不合法");
        return false;
    }
    return BudgetDao().upsert(budget, errorMessage);
}
