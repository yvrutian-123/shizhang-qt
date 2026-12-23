#pragma once

#include <QList>
#include <QString>

#include "models/Bill.h"
#include "models/Category.h"

// 记账业务服务
// 职责：
//   1. 通过 BillDao / CategoryDao 读写 SQLite 数据库；
//   2. 保存前做金额 / 数据校验；
//   3. 页面不直接访问数据库，统一调用本类。
class BillService
{
public:
    BillService();

    QList<Category> categories() const { return m_categories; }
    QString categoryName(int id) const;

    QList<Bill> allBills() const;
    QList<Bill> recentBills(int limit) const;

    // 组合筛选
    // yearMonth    : 月份（yyyy-MM），空字符串表示不限月份
    // typeFilter   : -1 全部，0 支出，1 收入
    // categoryId   : -1 全部分类
    // keyword      : 备注 / 分类名称模糊搜索
    QList<Bill> query(const QString &yearMonth, int typeFilter, int categoryId,
                      const QString &keyword) const;

    Bill findById(int id) const;

    // 新增 / 修改 / 删除；失败时通过 errorMessage 返回错误提示
    bool addBill(const Bill &bill, QString *errorMessage = nullptr);
    bool updateBill(const Bill &bill, QString *errorMessage = nullptr);
    bool removeBill(int id, QString *errorMessage = nullptr);

private:
    QList<Category> m_categories;
};
