#include "services/BillService.h"

#include "database/BillDao.h"
#include "database/CategoryDao.h"

namespace {

// 统一的数据校验，供新增与修改复用
bool validateBill(const Bill &bill, QString *errorMessage)
{
    if (bill.amount <= 0.0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("请输入大于 0 的金额");
        return false;
    }
    if (bill.categoryId <= 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("请选择分类");
        return false;
    }
    if (!bill.date.isValid()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("请选择有效的日期");
        return false;
    }
    if (bill.note.size() > 100) {
        if (errorMessage)
            *errorMessage = QStringLiteral("备注最多 100 个字符");
        return false;
    }
    return true;
}

} // namespace

BillService::BillService()
    : m_categories(CategoryDao().listAll())
{
}

QString BillService::categoryName(int id) const
{
    return categoryById(m_categories, id).name;
}

QList<Bill> BillService::allBills() const
{
    return BillDao().query(QString(), -1, -1, QString());
}

QList<Bill> BillService::recentBills(int limit) const
{
    QList<Bill> bills = allBills();
    if (limit >= 0 && bills.size() > limit)
        bills = bills.mid(0, limit);
    return bills;
}

QList<Bill> BillService::query(const QString &yearMonth, int typeFilter, int categoryId,
                               const QString &keyword) const
{
    return BillDao().query(yearMonth, typeFilter, categoryId, keyword);
}

Bill BillService::findById(int id) const
{
    return BillDao().findById(id);
}

bool BillService::addBill(const Bill &bill, QString *errorMessage)
{
    if (!validateBill(bill, errorMessage))
        return false;

    Bill stored = bill;
    return BillDao().insert(stored, errorMessage);
}

bool BillService::updateBill(const Bill &bill, QString *errorMessage)
{
    if (!validateBill(bill, errorMessage))
        return false;

    bool found = false;
    BillDao().findById(bill.id, &found);
    if (!found) {
        if (errorMessage)
            *errorMessage = QStringLiteral("账单不存在，无法修改");
        return false;
    }
    return BillDao().update(bill, errorMessage);
}

bool BillService::removeBill(int id, QString *errorMessage)
{
    return BillDao().remove(id, errorMessage);
}
