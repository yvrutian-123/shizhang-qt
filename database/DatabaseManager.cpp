#include "database/DatabaseManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "models/Category.h"

namespace {

const char *kConnectionName = "shizhang";
QString g_databasePathOverride;

// 数据库固定放在可执行文件同目录，避免依赖源码路径（中文路径会导致构建/编码问题）
QString databaseFilePath()
{
    if (!g_databasePathOverride.isEmpty())
        return g_databasePathOverride;

    return QCoreApplication::applicationDirPath() + QStringLiteral("/shizhang.db");
}

// 执行一条不需要结果集的 SQL，失败时记录到 errorMessage
bool execStatement(QSqlDatabase &db, const QString &sql, QString *errorMessage)
{
    QSqlQuery query(db);
    if (query.exec(sql))
        return true;

    if (errorMessage) {
        *errorMessage = QStringLiteral("执行 SQL 失败：%1\n%2")
                            .arg(query.lastError().text(), sql);
    }
    return false;
}

} // namespace

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

void DatabaseManager::setDatabasePath(const QString &path)
{
    g_databasePathOverride = path;
}

DatabaseManager::~DatabaseManager()
{
    // QCoreApplication 已析构时不再操作数据库，避免退出阶段的告警
    if (!QCoreApplication::instance())
        return;

    if (!QSqlDatabase::contains(QLatin1String(kConnectionName)))
        return;

    {
        QSqlDatabase db = QSqlDatabase::database(QLatin1String(kConnectionName), false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(QLatin1String(kConnectionName));
}

bool DatabaseManager::isDriverAvailable()
{
    return QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"));
}

bool DatabaseManager::open(QString *errorMessage)
{
    if (isOpen())
        return true;

    if (!isDriverAvailable()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("当前 Qt 环境缺少 QSQLITE 驱动，无法使用数据库。");
        return false;
    }

    const QString path = databaseFilePath();

    QSqlDatabase db;
    if (QSqlDatabase::contains(QLatin1String(kConnectionName)))
        db = QSqlDatabase::database(QLatin1String(kConnectionName), false);
    else
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QLatin1String(kConnectionName));

    db.setDatabaseName(path);
    if (!db.open()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("数据库打开失败：%1").arg(db.lastError().text());
        return false;
    }

    if (!createTables(errorMessage) || !seedCategories(errorMessage)) {
        db.close();
        return false;
    }

    qInfo() << "[DatabaseManager] SQLite 数据库已就绪：" << path;
    return true;
}

bool DatabaseManager::isOpen() const
{
    const QSqlDatabase db = database();
    return db.isValid() && db.isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(QLatin1String(kConnectionName), false);
}

bool DatabaseManager::createTables(QString *errorMessage)
{
    QSqlDatabase db = database();
    if (!db.isOpen()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("数据库尚未打开。");
        return false;
    }

    const QStringList statements = {
        QStringLiteral("PRAGMA foreign_keys = ON"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS categories ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "name TEXT NOT NULL,"
                       "type INTEGER NOT NULL DEFAULT 0,"
                       "icon TEXT NOT NULL DEFAULT '')"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS bills ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "amount REAL NOT NULL,"
                       "type INTEGER NOT NULL DEFAULT 0,"
                       "category_id INTEGER NOT NULL,"
                       "bill_date TEXT NOT NULL,"
                       "note TEXT NOT NULL DEFAULT '',"
                       "FOREIGN KEY (category_id) REFERENCES categories (id))"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS budgets ("
                       "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "year_month TEXT NOT NULL UNIQUE,"
                       "amount REAL NOT NULL DEFAULT 0)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_bills_date ON bills (bill_date)"),
    };

    for (const QString &sql : statements) {
        if (!execStatement(db, sql, errorMessage))
            return false;
    }
    return true;
}

bool DatabaseManager::seedCategories(QString *errorMessage)
{
    QSqlDatabase db = database();

    QSqlQuery countQuery(db);
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM categories")) || !countQuery.next()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("读取分类失败：%1").arg(countQuery.lastError().text());
        return false;
    }
    if (countQuery.value(0).toInt() > 0)
        return true;

    // 与记账页、账单页使用的分类 id 保持一致
    const QList<Category> defaults = {
        {1, QStringLiteral("餐饮"), BillType::Expense, QStringLiteral("餐")},
        {2, QStringLiteral("交通"), BillType::Expense, QStringLiteral("行")},
        {3, QStringLiteral("购物"), BillType::Expense, QStringLiteral("购")},
        {4, QStringLiteral("娱乐"), BillType::Expense, QStringLiteral("娱")},
        {5, QStringLiteral("学习"), BillType::Expense, QStringLiteral("学")},
        {6, QStringLiteral("医疗"), BillType::Expense, QStringLiteral("医")},
        {7, QStringLiteral("其他"), BillType::Expense, QStringLiteral("其")},
        {101, QStringLiteral("工资"), BillType::Income, QStringLiteral("薪")},
        {102, QStringLiteral("兼职"), BillType::Income, QStringLiteral("兼")},
        {103, QStringLiteral("奖金"), BillType::Income, QStringLiteral("奖")},
        {104, QStringLiteral("红包"), BillType::Income, QStringLiteral("红")},
        {105, QStringLiteral("其他"), BillType::Income, QStringLiteral("其")},
    };

    if (!db.transaction()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("开启事务失败：%1").arg(db.lastError().text());
        return false;
    }

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral(
        "INSERT INTO categories (id, name, type, icon) VALUES (?, ?, ?, ?)"));

    for (const Category &category : defaults) {
        insert.bindValue(0, category.id);
        insert.bindValue(1, category.name);
        insert.bindValue(2, static_cast<int>(category.type));
        insert.bindValue(3, category.icon);

        if (!insert.exec()) {
            db.rollback();
            if (errorMessage) {
                *errorMessage = QStringLiteral("写入默认分类失败：%1")
                                    .arg(insert.lastError().text());
            }
            return false;
        }
    }

    if (!db.commit()) {
        db.rollback();
        if (errorMessage)
            *errorMessage = QStringLiteral("提交默认分类失败：%1").arg(db.lastError().text());
        return false;
    }

    qInfo() << "[DatabaseManager] 已写入" << defaults.size() << "个默认分类";
    return true;
}
