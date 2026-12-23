#include "mainwindow/MainWindow.h"

#include <QDate>
#include <QMessageBox>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "ui/AddBillPage.h"
#include "ui/BillPage.h"
#include "ui/HomePage.h"
#include "ui/NavBar.h"
#include "ui/SettingsPage.h"
#include "ui/StatisticsPage.h"
#include "ui/Widgets.h"

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("appRoot"));
    setAttribute(Qt::WA_StyledBackground, true);
    setWindowTitle(QStringLiteral("拾账"));
    setMinimumSize(360, 620);

    // 预算从数据库读取；首次使用没有记录时 amount 为 0（首页显示“未设置预算”）
    const QString currentMonth = monthKey(QDate::currentDate());
    m_budget = m_budgetService.budgetOfMonth(currentMonth);
    if (m_budget.yearMonth.isEmpty())
        m_budget.yearMonth = currentMonth;

    setupUi();
    connectSignals();
    loadInitialData();
}

void MainWindow::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_stack = new QStackedWidget(this);
    m_homePage = new HomePage(this);
    m_addBillPage = new AddBillPage(this);
    m_billPage = new BillPage(this);
    m_statisticsPage = new StatisticsPage(this);
    m_settingsPage = new SettingsPage(this);

    m_stack->addWidget(m_homePage);       // 0 首页
    m_stack->addWidget(m_addBillPage);    // 1 记账
    m_stack->addWidget(m_billPage);       // 2 账单
    m_stack->addWidget(m_statisticsPage); // 3 统计
    m_stack->addWidget(m_settingsPage);   // 4 我的

    m_navBar = new NavBar(this);

    root->addWidget(m_stack, 1);
    root->addWidget(m_navBar);

    goToPage(PageHome);
}

void MainWindow::connectSignals()
{
    // ---------- 导航 ----------
    connect(m_navBar, &NavBar::currentChanged, this, &MainWindow::goToPage);

    // ---------- 首页 ----------
    connect(m_homePage, &HomePage::quickAddRequested, this,
            [this] { goToPage(PageAddBill); });
    connect(m_homePage, &HomePage::billsRequested, this,
            [this] { goToPage(PageBills); });

    // ---------- 记账页 ----------
    connect(m_addBillPage, &AddBillPage::billSaved, this, &MainWindow::handleBillSaved);

    // ---------- 账单页 ----------
    connect(m_billPage, &BillPage::filtersChanged, this, &MainWindow::refreshBills);
    connect(m_billPage, &BillPage::refreshRequested, this, &MainWindow::refreshBills);
    connect(m_billPage, &BillPage::billDetailRequested, this, &MainWindow::handleBillDetail);
    connect(m_billPage, &BillPage::billDeleteRequested, this, &MainWindow::handleBillDelete);
    connect(m_billPage, &BillPage::billEditRequested, this, [this](int) {
        QMessageBox::information(this, QStringLiteral("修改账单"),
                                 QStringLiteral("修改功能将在后续版本开放，"
                                                "可先删除该账单后重新记录。"));
    });

    // ---------- 统计页 ----------
    connect(m_statisticsPage, &StatisticsPage::monthChanged, this,
            &MainWindow::refreshStatistics);

    // ---------- 我的页 ----------
    connect(m_settingsPage, &SettingsPage::budgetChanged, this, [this](double amount) {
        Budget budget;
        budget.yearMonth = monthKey(QDate::currentDate());
        budget.amount = amount;

        QString error;
        if (!m_budgetService.saveBudget(budget, &error)) {
            QMessageBox::warning(this, QStringLiteral("保存失败"), error);
            return;
        }
        m_budget = budget;
        refreshHome();
    });
    connect(m_settingsPage, &SettingsPage::darkModeToggled, this, [this](bool enabled) {
        if (!enabled)
            return;
        QMessageBox::information(this, QStringLiteral("深色模式"),
                                 QStringLiteral("深色模式将在后续版本提供，当前仅保留切换入口。"));
        m_settingsPage->setDarkMode(false);
    });
}

void MainWindow::loadInitialData()
{
    const QList<Category> categories = m_billService.categories();
    m_homePage->setCategories(categories);
    m_addBillPage->setCategories(categories);
    m_billPage->setCategories(categories);
    m_settingsPage->setCategories(categories);
    m_settingsPage->setBudgetAmount(m_budget.amount);

    refreshHome();
    refreshBills();
    refreshStatistics(m_statisticsPage->currentMonth());
}

void MainWindow::goToPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;

    m_stack->setCurrentIndex(index);
    if (m_navBar->currentIndex() != index)
        m_navBar->setCurrentIndex(index);

    // 进入页面时刷新一次，保证看到的是最新数据
    switch (index) {
    case PageHome:
        refreshHome();
        break;
    case PageBills:
        refreshBills();
        break;
    case PageStatistics:
        refreshStatistics(m_statisticsPage->currentMonth());
        break;
    default:
        break;
    }
}

void MainWindow::refreshHome()
{
    const QString currentMonth = monthKey(QDate::currentDate());
    const QList<Bill> bills = m_billService.allBills();

    const MonthlyStatistics statistics = m_statisticsService.monthlyStatistics(
        bills, m_billService.categories(), currentMonth, 1);

    m_homePage->setOverview(statistics);
    m_homePage->setBudget(m_budget.amount, statistics.expense);
    m_homePage->setRecentBills(m_billService.recentBills(5));
}

void MainWindow::refreshBills()
{
    const QList<Bill> bills = m_billService.query(
        m_billPage->currentMonth(),
        m_billPage->currentTypeFilter(),
        m_billPage->currentCategoryFilter(),
        m_billPage->currentKeyword());
    m_billPage->setBills(bills);
}

void MainWindow::refreshStatistics(const QString &yearMonth)
{
    const QString month = yearMonth.isEmpty() ? monthKey(QDate::currentDate()) : yearMonth;
    const MonthlyStatistics statistics = m_statisticsService.monthlyStatistics(
        m_billService.allBills(), m_billService.categories(), month, 6);
    m_statisticsPage->setStatistics(statistics);
}

void MainWindow::handleBillSaved(const Bill &bill)
{
    QString error;
    if (!m_billService.addBill(bill, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }

    m_addBillPage->resetForm();
    refreshHome();
    refreshBills();
    refreshStatistics(m_statisticsPage->currentMonth());
    goToPage(PageHome);
}

void MainWindow::handleBillDetail(int billId)
{
    const Bill bill = m_billService.findById(billId);
    if (bill.id < 0)
        return;

    const QString typeText = billTypeText(bill.type);
    const QString sign = bill.type == BillType::Income ? QStringLiteral("+")
                                                       : QStringLiteral("-");
    const QString amountText = QStringLiteral("%1¥ %2").arg(sign, formatAmount(bill.amount));
    const QString noteText = bill.note.isEmpty() ? QStringLiteral("（无备注）") : bill.note;

    QMessageBox::information(
        this, QStringLiteral("账单详情"),
        QStringLiteral("%1 · %2\n金额：%3\n日期：%4\n备注：%5")
            .arg(m_billService.categoryName(bill.categoryId), typeText, amountText,
                 bill.date.toString(QStringLiteral("yyyy年M月d日")), noteText));
}

void MainWindow::handleBillDelete(int billId)
{
    const auto answer = QMessageBox::question(this, QStringLiteral("删除账单"),
                                              QStringLiteral("确定要删除这条账单吗？"),
                                              QMessageBox::Yes | QMessageBox::No,
                                              QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    if (!m_billService.removeBill(billId)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"),
                             QStringLiteral("账单不存在或已被删除。"));
        return;
    }

    refreshHome();
    refreshBills();
    refreshStatistics(m_statisticsPage->currentMonth());
}
