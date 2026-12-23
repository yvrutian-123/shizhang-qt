#include "database/CategoryDao.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include "database/DatabaseManager.h"

namespace {

const char *kColumns = "id, name, type, icon";

void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage)
        *errorMessage = message;
}

} // namespace

Category CategoryDao::fromQuery(const QSqlQuery &query)
{
    Category category;
    category.id = query.value(0).toInt();
    category.name = query.value(1).toString();
    category.type = query.value(2).toInt() == 1 ? BillType::Income : BillType::Expense;
    category.icon = query.value(3).toString();
    return category;
}

QList<Category> CategoryDao::listAll(QString *errorMessage) const
{
    QList<Category> categories;

    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.isOpen()) {
        setError(errorMessage, QStringLiteral("数据库尚未打开，无法读取分类。"));
        return categories;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT %1 FROM categories ORDER BY type ASC, id ASC")
                      .arg(QString::fromLatin1(kColumns)));

    if (!query.exec()) {
        setError(errorMessage, QStringLiteral("读取分类失败：%1").arg(query.lastError().text()));
        return categories;
    }

    while (query.next())
        categories.append(fromQuery(query));

    return categories;
}
