#pragma once

#include <QDate>
#include <QString>

// 收支类型：0 支出，1 收入
enum class BillType
{
    Expense = 0,
    Income = 1
};

// 账单数据模型：UI、Service 之间统一使用该结构传递数据
struct Bill
{
    int id = -1;                        // 唯一标识，-1 表示尚未保存
    double amount = 0.0;                // 金额（始终为正数，收支方向由 type 决定）
    BillType type = BillType::Expense;  // 收支类型
    int categoryId = -1;                // 分类 id
    QDate date;                         // 记账日期
    QString note;                       // 备注
};

// 收支类型的中文名称，用于界面显示
inline QString billTypeText(BillType type)
{
    return type == BillType::Income ? QStringLiteral("收入") : QStringLiteral("支出");
}

// 月份标识（yyyy-MM）：预算、账单筛选与统计统一使用该格式
inline QString monthKey(const QDate &date)
{
    return date.toString(QStringLiteral("yyyy-MM"));
}
