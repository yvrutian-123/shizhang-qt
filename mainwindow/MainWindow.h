#pragma once

#include <QWidget>

#include "models/Budget.h"
#include "services/BillService.h"
#include "services/BudgetService.h"
#include "services/StatisticsService.h"

class QStackedWidget;
class NavBar;
class HomePage;
class AddBillPage;
class BillPage;
class StatisticsPage;
class SettingsPage;

// 主窗口：只负责页面容器、底部导航与页面之间的信号转发
// 页面之间不直接互相调用，统一由 MainWindow 协调数据刷新
class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    // 与 NavBar 的索引一一对应
    enum PageIndex {
        PageHome = 0,
        PageAddBill = 1,
        PageBills = 2,
        PageStatistics = 3,
        PageSettings = 4
    };

    void setupUi();
    void connectSignals();
    void loadInitialData();

    void goToPage(int index);

    void refreshHome();
    void refreshBills();
    void refreshStatistics(const QString &yearMonth);

    void handleBillSaved(const Bill &bill);
    void handleBillDetail(int billId);
    void handleBillDelete(int billId);

    QStackedWidget *m_stack = nullptr;
    NavBar *m_navBar = nullptr;
    HomePage *m_homePage = nullptr;
    AddBillPage *m_addBillPage = nullptr;
    BillPage *m_billPage = nullptr;
    StatisticsPage *m_statisticsPage = nullptr;
    SettingsPage *m_settingsPage = nullptr;

    BillService m_billService;
    StatisticsService m_statisticsService;
    BudgetService m_budgetService;
    Budget m_budget;
};
