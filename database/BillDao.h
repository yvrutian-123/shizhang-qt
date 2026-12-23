#pragma once

#include <QList>
#include <QString>

#include "models/Bill.h"

class QSqlQuery;

// 账单数据访问对象：只负责 SQL 与 Bill 之间的转换，不处理业务校验。
class BillDao
{
public:
    // 新增账单，成功后回填 bill.id
    bool insert(Bill &bill, QString *errorMessage = nullptr);
    bool update(const Bill &bill, QString *errorMessage = nullptr);
    bool remove(int id, QString *errorMessage = nullptr);

    Bill findById(int id, bool *found = nullptr) const;

    // 组合查询
    // yearMonth  : 月份（yyyy-MM），空字符串表示不限月份
    // typeFilter : -1 全部，0 支出，1 收入
    // categoryId : -1 全部分类
    // keyword    : 同时匹配备注与分类名称
    QList<Bill> query(const QString &yearMonth, int typeFilter, int categoryId,
                      const QString &keyword, QString *errorMessage = nullptr) const;

private:
    static Bill fromQuery(const QSqlQuery &query);
};
