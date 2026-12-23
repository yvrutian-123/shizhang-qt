#include "database/BudgetDao.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "database/DatabaseManager.h"

namespace {

void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage)
        *errorMessage = message;
}

} // namespace

Budget BudgetDao::findByMonth(const QString &yearMonth, bool *found) const
{
    if (found)
        *found = false;

    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen())
        return Budget();

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT id, year_month, amount FROM budgets WHERE year_month = ?"));
    query.addBindValue(yearMonth);
    if (!query.exec() || !query.next())
        return Budget();

    Budget budget;
    budget.id = query.value(0).toInt();
    budget.yearMonth = query.value(1).toString();
    budget.amount = query.value(2).toDouble();

    if (found)
        *found = true;
    return budget;
}

bool BudgetDao::upsert(Budget &budget, QString *errorMessage)
{
    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法保存预算。"));
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO budgets (year_month, amount) VALUES (?, ?) "
        "ON CONFLICT(year_month) DO UPDATE SET amount = excluded.amount"));
    query.addBindValue(budget.yearMonth);
    query.addBindValue(budget.amount);

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("保存预算失败：%1").arg(query.lastError().text()));
        return false;
    }

    // 重新查询一次，把自增 id 回填给调用方
    bool found = false;
    const Budget stored = findByMonth(budget.yearMonth, &found);
    if (found)
        budget.id = stored.id;
    return true;
}
