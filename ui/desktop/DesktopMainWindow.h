#pragma once

#include <QList>
#include <QWidget>

#include "models/Budget.h"
#include "services/BillService.h"
#include "services/BudgetService.h"
#include "services/StatisticsService.h"

class QLabel;
class QStackedWidget;
class QToolButton;
class DesktopHomePage;
class DesktopAddPage;
class DesktopBillsPage;
class DesktopStatsPage;
class DesktopSettingsPage;

// 桌面端主窗口：左侧导航 + 顶栏 + 五页内容容器，统一协调业务刷新
class DesktopMainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopMainWindow(QWidget *parent = nullptr);

    // 供截图 / 演示使用：直接切换到指定页面（0 首页 1 记账 2 账单 3 统计 4 我的）
    void showPage(int index);

private:
    enum PageIndex { PageHome = 0, PageAddBill = 1, PageBills = 2, PageStatistics = 3, PageSettings = 4 };

    void setupUi();
    void connectSignals();
    void loadInitialData();
    void refreshHome();
    void refreshBills();
    void refreshStatistics(const QString &yearMonth);

    void handleBillSaved(const Bill &bill);
    void handleBillDetail(int billId);
    void handleBillEdit(int billId);
    void handleBillDelete(int billId);

    QStackedWidget *m_stack = nullptr;
    QLabel *m_topTitle = nullptr;
    QList<QToolButton *> m_navButtons;

    DesktopHomePage *m_homePage = nullptr;
    DesktopAddPage *m_addPage = nullptr;
    DesktopBillsPage *m_billsPage = nullptr;
    DesktopStatsPage *m_statsPage = nullptr;
    DesktopSettingsPage *m_settingsPage = nullptr;

    BillService m_billService;
    StatisticsService m_statisticsService;
    BudgetService m_budgetService;
    Budget m_budget;
};
