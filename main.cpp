#include <QApplication>
#include <QDate>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QMessageBox>
#include <QScreen>
#include <QTimer>

#include "database/DatabaseManager.h"
#include "services/BillService.h"
#include "services/BudgetService.h"
#include "ui/desktop/DesktopMainWindow.h"
#include "ui/desktop/Theme.h"

namespace {

struct ShotTask { int page; QString path; };

// 演示数据：仅在账单为空时写入，用于汇报截图，不影响正常用户数据
void seedDemoData()
{
    BillService service;
    if (!service.allBills().isEmpty())
        return;

    struct Record { int day; double amount; int categoryId; int type; const char *note; };
    const QVector<Record> records = {
        {2, 6800.00, 101, 1, "本月工资"},
        {3, 32.50, 1, 0, "午餐"},
        {3, 18.00, 2, 0, "地铁"},
        {4, 128.00, 3, 0, "日用品"},
        {5, 45.00, 1, 0, "晚餐"},
        {6, 68.00, 4, 0, "电影票"},
        {8, 26.80, 1, 0, "早餐"},
        {9, 220.00, 5, 0, "教材"},
        {11, 88.00, 1, 0, "聚餐"},
        {12, 36.00, 2, 0, "打车"},
        {14, 156.00, 3, 0, "衣服"},
        {15, 1200.00, 102, 1, "兼职收入"},
        {16, 59.90, 4, 0, "视频会员"},
        {18, 42.00, 1, 0, "午餐"},
        {20, 78.00, 7, 0, "其他支出"},
        {21, 320.00, 5, 0, "课程"},
        {23, 19.90, 1, 0, "咖啡"},
        {25, 199.00, 3, 0, "购物"}
    };

    const QDate today = QDate::currentDate();
    for (int back = 5; back >= 0; --back) {
        const QDate anchor = today.addMonths(-back);
        const int year = anchor.year();
        const int month = anchor.month();
        const int days = QDate(year, month, 1).daysInMonth();

        for (const Record &record : records) {
            if (back > 0 && (record.day % 3 == 0 || (record.type == 1 && record.day > 10)))
                continue;
            Bill bill;
            bill.amount = back == 0 ? record.amount : record.amount * (0.72 + (back % 3) * 0.12);
            bill.type = static_cast<BillType>(record.type);
            bill.categoryId = record.categoryId;
            bill.date = QDate(year, month, qMin(record.day, days));
            bill.note = QString::fromUtf8(record.note);
            service.addBill(bill);
        }
    }

    BudgetService budgetService;
    Budget budget = budgetService.budgetOfMonth(monthKey(today));
    if (budget.yearMonth.isEmpty())
        budget.yearMonth = monthKey(today);
    budget.amount = 3000.0;
    budgetService.saveBudget(budget);
}

void setupWindowGeometry(QWidget &window)
{
    const QRect available = window.screen()->availableGeometry();
    const int width = qMin(1440, available.width() - 80);
    const int height = qMin(900, available.height() - 80);
    window.resize(width, height);
    window.move(available.center() - QPoint(width / 2, height / 2));
}

int pageIndex(const QString &name)
{
    if (name == QStringLiteral("home")) return 0;
    if (name == QStringLiteral("add")) return 1;
    if (name == QStringLiteral("bills")) return 2;
    if (name == QStringLiteral("stats")) return 3;
    if (name == QStringLiteral("settings")) return 4;
    return -1;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("拾账"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    QApplication::setOrganizationName(QStringLiteral("ShizhangTeam"));

    QFont appFont(QStringLiteral("Microsoft YaHei UI"));
    appFont.setPointSize(10);
    app.setFont(appFont);

    const QStringList args = app.arguments();
    bool demoMode = false;
    bool darkMode = false;
    QVector<ShotTask> shots;

    for (const QString &arg : args) {
        if (arg.startsWith(QStringLiteral("--db="))) {
            DatabaseManager::setDatabasePath(arg.mid(5));
        } else if (arg == QStringLiteral("--demo")) {
            demoMode = true;
        } else if (arg == QStringLiteral("--dark")) {
            darkMode = true;
        } else if (arg.startsWith(QStringLiteral("--shot="))) {
            const QString spec = arg.mid(7);
            const QString pageName = spec.section(QLatin1Char(':'), 0, 0);
            const QString path = spec.section(QLatin1Char(':'), 1);
            const int index = pageIndex(pageName);
            if (index >= 0 && !path.isEmpty())
                shots.append({index, path});
        }
    }

    QString databaseError;
    if (!DatabaseManager::instance().open(&databaseError)) {
        QMessageBox::critical(nullptr, QStringLiteral("拾账"),
                              QStringLiteral("数据库初始化失败：\n%1").arg(databaseError));
        return 1;
    }

    if (demoMode)
        seedDemoData();

    if (darkMode)
        Theme::setDark(true);
    else
        Theme::apply();

    DesktopMainWindow window;
    setupWindowGeometry(window);
    window.show();

    if (!shots.isEmpty()) {
        for (const ShotTask &task : shots) {
            window.showPage(task.page);
            window.repaint();
            QApplication::processEvents();
            window.grab().save(task.path);
        }
        return 0;
    }

    return app.exec();
}
