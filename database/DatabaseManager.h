#pragma once

#include <QSqlDatabase>
#include <QString>

// 全局唯一的 SQLite 连接管理器
// 职责：
//   1. 打开项目根目录下的 shizhang.db（源码目录不可写时退回可执行文件目录）；
//   2. 首次运行时自动建表并写入默认分类（事务保证要么全部成功，要么全部回滚）；
//   3. 其他模块统一通过 database() 复用同一条连接，不允许各自 addDatabase。
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    // 允许命令行 / 演示模式覆盖数据库路径；须在 open() 之前调用
    static void setDatabasePath(const QString &path);

    // 打开数据库并完成建表 / 初始分类；失败时通过 errorMessage 返回原因
    bool open(QString *errorMessage = nullptr);

    // 当前连接；未打开时返回无效的 QSqlDatabase
    QSqlDatabase database() const;

private:
    bool isOpen() const;

    // 当前 Qt 是否带有 QSQLITE 驱动（Qt 官方安装包自带）
    static bool isDriverAvailable();

    DatabaseManager() = default;
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool createTables(QString *errorMessage);
    bool seedCategories(QString *errorMessage);
};
