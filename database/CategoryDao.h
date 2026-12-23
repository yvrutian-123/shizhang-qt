#pragma once

#include <QList>
#include <QString>

#include "models/Category.h"

class QSqlQuery;

// 分类数据访问对象。当前项目只需要读取分类，新增 / 修改留待后续扩展。
class CategoryDao
{
public:
    // 查询全部分类（按收支类型、id 排序）
    QList<Category> listAll(QString *errorMessage = nullptr) const;

private:
    static Category fromQuery(const QSqlQuery &query);
};
