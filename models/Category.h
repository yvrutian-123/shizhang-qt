#pragma once

#include <QList>
#include <QString>

#include "models/Bill.h"

// 账单分类数据模型
struct Category
{
    int id = -1;                                  // 分类 id
    QString name;                                 // 分类名称，例如「餐饮」
    BillType type = BillType::Expense;            // 该分类属于支出还是收入
    QString icon;                                 // 图标文字（当前用一个汉字，由 CategoryBadge 画成圆形徽标）
};

// 按 id 在分类列表中查找；找不到时返回「未分类」兜底，避免界面出现空白
inline Category categoryById(const QList<Category> &categories, int id)
{
    for (const Category &category : categories) {
        if (category.id == id)
            return category;
    }

    Category fallback;
    fallback.id = id;
    fallback.name = QStringLiteral("未分类");
    fallback.icon = QStringLiteral("账");
    return fallback;
}
