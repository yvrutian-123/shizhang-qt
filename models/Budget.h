#pragma once

#include <QString>

// 月度预算数据模型
struct Budget
{
    int id = -1;               // 唯一标识，-1 表示尚未保存
    QString yearMonth;         // 预算所属月份，格式 yyyy-MM
    double amount = 0.0;       // 预算总额

    bool isValid() const
    {
        return amount >= 0.0 && yearMonth.size() == 7;
    }
};
