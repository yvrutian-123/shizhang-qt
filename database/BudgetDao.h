#pragma once

#include <QString>

#include "models/Budget.h"

// 预算数据访问对象：按月份保存一条预算记录。
class BudgetDao
{
public:
    Budget findByMonth(const QString &yearMonth, bool *found = nullptr) const;

    // 存在该月份则更新金额，不存在则插入
    bool upsert(Budget &budget, QString *errorMessage = nullptr);
};
