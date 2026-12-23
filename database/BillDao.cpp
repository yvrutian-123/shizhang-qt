#include "database/BillDao.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <utility>

#include "database/DatabaseManager.h"

namespace {

const char *kColumns = "b.id, b.amount, b.type, b.category_id, b.bill_date, b.note";

void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage)
        *errorMessage = message;
}

} // namespace

Bill BillDao::fromQuery(const QSqlQuery &query)
{
    Bill bill;
    bill.id = query.value(0).toInt();
    bill.amount = query.value(1).toDouble();
    bill.type = query.value(2).toInt() == 1 ? BillType::Income : BillType::Expense;
    bill.categoryId = query.value(3).toInt();
    bill.date = QDate::fromString(query.value(4).toString(), QStringLiteral("yyyy-MM-dd"));
    bill.note = query.value(5).toString();
    return bill;
}

bool BillDao::insert(Bill &bill, QString *errorMessage)
{
    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法保存账单。"));
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO bills (amount, type, category_id, bill_date, note) "
        "VALUES (?, ?, ?, ?, ?)"));
    query.addBindValue(bill.amount);
    query.addBindValue(static_cast<int>(bill.type));
    query.addBindValue(bill.categoryId);
    query.addBindValue(bill.date.toString(QStringLiteral("yyyy-MM-dd")));
    query.addBindValue(bill.note);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("保存账单失败：%1").arg(query.lastError().text()));
        return false;
    }

    bill.id = query.lastInsertId().toInt();
    return true;
}

bool BillDao::update(const Bill &bill, QString *errorMessage)
{
    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法修改账单。"));
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE bills SET amount = ?, type = ?, category_id = ?, bill_date = ?, note = ? "
        "WHERE id = ?"));
    query.addBindValue(bill.amount);
    query.addBindValue(static_cast<int>(bill.type));
    query.addBindValue(bill.categoryId);
    query.addBindValue(bill.date.toString(QStringLiteral("yyyy-MM-dd")));
    query.addBindValue(bill.note);
    query.addBindValue(bill.id);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("修改账单失败：%1").arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool BillDao::remove(int id, QString *errorMessage)
{
    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法删除账单。"));
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM bills WHERE id = ?"));
    query.addBindValue(id);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("删除账单失败：%1").arg(query.lastError().text()));
        return false;
    }
    if (query.numRowsAffected() == 0) {
        setError(errorMessage, QStringLiteral("账单不存在或已被删除。"));
        return false;
    }
    return true;
}

Bill BillDao::findById(int id, bool *found) const
{
    if (found)
        *found = false;

    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen())
        return Bill();

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT %1 FROM bills b WHERE b.id = ?")
                      .arg(QString::fromLatin1(kColumns)));
    query.addBindValue(id);
    if (!query.exec() || !query.next())
        return Bill();

    if (found)
        *found = true;
    return fromQuery(query);
}

QList<Bill> BillDao::query(const QString &yearMonth, int typeFilter, int categoryId,
                           const QString &keyword, QString *errorMessage) const
{
    QList<Bill> bills;

    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法查询账单。"));
        return bills;
    }

    QString sql = QStringLiteral("SELECT %1 FROM bills b "
                                 "JOIN categories c ON c.id = b.category_id "
                                 "WHERE 1 = 1")
                      .arg(QString::fromLatin1(kColumns));
    QVariantList args;

    if (!yearMonth.isEmpty()) {
        sql += QStringLiteral(" AND substr(b.bill_date, 1, 7) = ?");
        args << yearMonth;
    }
    if (typeFilter >= 0) {
        sql += QStringLiteral(" AND b.type = ?");
        args << typeFilter;
    }
    if (categoryId > 0) {
        sql += QStringLiteral(" AND b.category_id = ?");
        args << categoryId;
    }

    const QString trimmedKeyword = keyword.trimmed();
    if (!trimmedKeyword.isEmpty()) {
        sql += QStringLiteral(" AND (b.note LIKE ? OR c.name LIKE ?)");
        const QString like = QStringLiteral("%%1%").arg(trimmedKeyword);
        args << like << like;
    }
    sql += QStringLiteral(" ORDER BY b.bill_date DESC, b.id DESC");

    QSqlQuery query(db);
    query.prepare(sql);
    for (const QVariant &arg : std::as_const(args))
        query.addBindValue(arg);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("查询账单失败：%1").arg(query.lastError().text()));
        return bills;
    }

    while (query.next())
        bills.append(fromQuery(query));

    return bills;
}
