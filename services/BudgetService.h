#pragma once

#include <QString>

#include "models/Budget.h"

// 预算业务服务：按月份读取与保存预算。
class BudgetService
{
public:
    // 无记录时返回 id = -1、amount = 0 的 Budget
    Budget budgetOfMonth(const QString &yearMonth) const;

    // 保存（不存在则插入，存在则更新），成功后回填 budget.id
    bool saveBudget(Budget &budget, QString *errorMessage = nullptr);
};
