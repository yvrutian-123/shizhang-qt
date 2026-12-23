#include "ui/desktop/DesktopMainWindow.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QLocale>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QTime>
#include <QToolButton>
#include <QVBoxLayout>

#include "ui/Widgets.h"
#include "ui/desktop/DesktopAddPage.h"
#include "ui/desktop/DesktopBillsPage.h"
#include "ui/desktop/DesktopHomePage.h"
#include "ui/desktop/DesktopSettingsPage.h"
#include "ui/desktop/DesktopStatsPage.h"
#include "ui/desktop/Theme.h"

namespace {

QIcon tintedIcon(const QString &path, const QColor &color)
{
    QPixmap source(path);
    if (source.isNull())
        return QIcon();
    const QPixmap scaled = source.scaled(44, 44, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPixmap tinted(scaled.size());
    tinted.fill(Qt::transparent);
    QPainter painter(&tinted);
    painter.drawPixmap(0, 0, scaled);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(tinted.rect(), color);
    painter.end();
    tinted.setDevicePixelRatio(2.0);
    return QIcon(tinted);
}

QString greeting()
{
    const int hour = QTime::currentTime().hour();
    if (hour >= 5 && hour < 11) return QStringLiteral("早上好");
    if (hour >= 11 && hour < 13) return QStringLiteral("中午好");
    if (hour >= 13 && hour < 18) return QStringLiteral("下午好");
    return QStringLiteral("晚上好");
}

} // namespace

DesktopMainWindow::DesktopMainWindow(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("appRoot"));
    setAttribute(Qt::WA_StyledBackground, true);
    setWindowTitle(QStringLiteral("拾账 · 桌面版"));
    setMinimumSize(1080, 680);

    const QString currentMonth = monthKey(QDate::currentDate());
    m_budget = m_budgetService.budgetOfMonth(currentMonth);
    if (m_budget.yearMonth.isEmpty())
        m_budget.yearMonth = currentMonth;

    setupUi();
    connectSignals();
    loadInitialData();
}

void DesktopMainWindow::setupUi()
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ---------- 左侧导航 ----------
    auto *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setAttribute(Qt::WA_StyledBackground, true);
    sidebar->setFixedWidth(218);
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(16, 22, 14, 18);
    sideLayout->setSpacing(6);

    auto *logoRow = new QHBoxLayout;
    auto *logo = new QFrame(sidebar);
    logo->setFixedSize(40, 40);
    logo->setStyleSheet(QStringLiteral(
        "background:#79BFA3;border-radius:12px;color:#FFFFFF;font-size:18px;font-weight:700;"));
    auto *logoText = new QLabel(QStringLiteral("拾"), logo);
    logoText->setAlignment(Qt::AlignCenter);
    auto *brandLayout = new QVBoxLayout(logo);
    brandLayout->setContentsMargins(0, 0, 0, 0);
    brandLayout->addWidget(logoText);
    logoRow->addWidget(logo);
    auto *brandText = new QVBoxLayout;
    brandText->setSpacing(2);
    brandText->addWidget(createLabel(QStringLiteral("拾账"), "section", sidebar));
    brandText->addWidget(createLabel(QStringLiteral("SHIZHANG DESKTOP"), "secondary", sidebar));
    logoRow->addLayout(brandText);
    sideLayout->addLayout(logoRow);
    sideLayout->addSpacing(28);

    const QStringList texts = {QStringLiteral("总览"), QStringLiteral("记一笔"),
                               QStringLiteral("账单"), QStringLiteral("统计"),
                               QStringLiteral("我的")};
    const QStringList icons = {QStringLiteral(":/icons/nav_home.svg"),
                               QStringLiteral(":/icons/nav_add.svg"),
                               QStringLiteral(":/icons/nav_bill.svg"),
                               QStringLiteral(":/icons/nav_stats.svg"),
                               QStringLiteral(":/icons/nav_me.svg")};

    auto *navGroup = new QButtonGroup(this);
    navGroup->setExclusive(true);
    for (int i = 0; i < texts.size(); ++i) {
        auto *button = new QToolButton(sidebar);
        button->setText(QStringLiteral("  ") + texts.at(i));
        button->setCheckable(true);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setIconSize(QSize(20, 20));
        button->setProperty("nav", true);
        button->setCursor(Qt::PointingHandCursor);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumHeight(46);
        button->setIcon(tintedIcon(icons.at(i), QColor(0x92, 0x9D, 0x96)));
        navGroup->addButton(button, i);
        sideLayout->addWidget(button);
        m_navButtons.append(button);
        connect(button, &QToolButton::toggled, this, [this, button, icons, i](bool checked) {
            button->setIcon(tintedIcon(icons.at(i),
                                       checked ? QColor(0x79, 0xBF, 0xA3) : QColor(0x92, 0x9D, 0x96)));
        });
    }
    connect(navGroup, &QButtonGroup::idClicked, this, &DesktopMainWindow::showPage);
    m_navButtons.first()->setChecked(true);

    sideLayout->addStretch();
    auto *footer = createLabel(QStringLiteral("Qt 6 · SQLite\n本地数据安全存储"), "secondary", sidebar);
    footer->setAlignment(Qt::AlignLeft | Qt::AlignBottom);
    sideLayout->addWidget(footer);

    // ---------- 右侧：顶栏 + 页面 ----------
    auto *right = new QVBoxLayout;
    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(0);

    auto *topbar = new QFrame(this);
    topbar->setObjectName(QStringLiteral("topbar"));
    topbar->setAttribute(Qt::WA_StyledBackground, true);
    topbar->setFixedHeight(72);
    auto *topLayout = new QHBoxLayout(topbar);
    topLayout->setContentsMargins(28, 0, 28, 0);
    topLayout->setSpacing(14);

    auto *titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(2);
    m_topTitle = createLabel(QStringLiteral("总览"), "section", topbar);
    auto *subtitle = createLabel(QString(), "secondary", topbar);
    subtitle->setText(greeting() + QStringLiteral("，欢迎回来"));
    titleColumn->addWidget(m_topTitle);
    titleColumn->addWidget(subtitle);
    topLayout->addLayout(titleColumn);
    topLayout->addStretch();

    auto *dateChip = new QLabel(QLocale(QLocale::Chinese, QLocale::China)
                                    .toString(QDate::currentDate(), QStringLiteral("yyyy年M月d日 dddd")),
                                topbar);
    dateChip->setProperty("role", "secondary");
    topLayout->addWidget(dateChip);

    auto *addButton = new QPushButton(QStringLiteral("＋ 记一笔"), topbar);
    addButton->setProperty("variant", "primary");
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setMinimumHeight(40);
    connect(addButton, &QPushButton::clicked, this, [this] { showPage(PageAddBill); });
    topLayout->addWidget(addButton);
    right->addWidget(topbar);

    m_stack = new QStackedWidget(this);
    m_homePage = new DesktopHomePage(m_stack);
    m_addPage = new DesktopAddPage(m_stack);
    m_billsPage = new DesktopBillsPage(m_stack);
    m_statsPage = new DesktopStatsPage(m_stack);
    m_settingsPage = new DesktopSettingsPage(m_stack);
    m_stack->addWidget(m_homePage);
    m_stack->addWidget(m_addPage);
    m_stack->addWidget(m_billsPage);
    m_stack->addWidget(m_statsPage);
    m_stack->addWidget(m_settingsPage);
    right->addWidget(m_stack, 1);

    root->addWidget(sidebar);
    root->addLayout(right, 1);
}

void DesktopMainWindow::connectSignals()
{
    connect(m_homePage, &DesktopHomePage::addRequested, this, [this] { showPage(PageAddBill); });
    connect(m_homePage, &DesktopHomePage::billsRequested, this, [this] { showPage(PageBills); });
    connect(m_addPage, &DesktopAddPage::billSaved, this, &DesktopMainWindow::handleBillSaved);

    connect(m_billsPage, &DesktopBillsPage::filtersChanged, this, &DesktopMainWindow::refreshBills);
    connect(m_billsPage, &DesktopBillsPage::billDetailRequested, this, &DesktopMainWindow::handleBillDetail);
    connect(m_billsPage, &DesktopBillsPage::billEditRequested, this, &DesktopMainWindow::handleBillEdit);
    connect(m_billsPage, &DesktopBillsPage::billDeleteRequested, this, &DesktopMainWindow::handleBillDelete);

    connect(m_statsPage, &DesktopStatsPage::monthChanged, this, &DesktopMainWindow::refreshStatistics);

    connect(m_settingsPage, &DesktopSettingsPage::budgetChanged, this, [this](double amount) {
        Budget budget;
        budget.yearMonth = monthKey(QDate::currentDate());
        budget.amount = amount;
        QString error;
        if (!m_budgetService.saveBudget(budget, &error)) {
            QMessageBox::warning(this, QStringLiteral("保存失败"), error);
            return;
        }
        m_budget = budget;
        m_settingsPage->setBudgetAmount(amount);
        refreshHome();
        QMessageBox::information(this, QStringLiteral("保存成功"), QStringLiteral("本月预算已更新。"));
    });
    connect(m_settingsPage, &DesktopSettingsPage::darkModeToggled, this, [this](bool enabled) {
        Theme::setDark(enabled);
    });
}

void DesktopMainWindow::loadInitialData()
{
    const QList<Category> categories = m_billService.categories();
    m_homePage->setCategories(categories);
    m_addPage->setCategories(categories);
    m_billsPage->setCategories(categories);
    m_settingsPage->setCategories(categories);
    m_settingsPage->setBudgetAmount(m_budget.amount);

    refreshHome();
    refreshBills();
    refreshStatistics(m_statsPage->currentMonth());
}

void DesktopMainWindow::showPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;
    m_stack->setCurrentIndex(index);
    if (m_navButtons.at(index) && !m_navButtons.at(index)->isChecked())
        m_navButtons.at(index)->setChecked(true);

    static const QStringList titles = {QStringLiteral("总览"), QStringLiteral("记一笔"),
                                       QStringLiteral("账单"), QStringLiteral("数据统计"),
                                       QStringLiteral("我的")};
    if (m_topTitle)
        m_topTitle->setText(titles.value(index));

    switch (index) {
    case PageHome: refreshHome(); break;
    case PageBills: refreshBills(); break;
    case PageStatistics: refreshStatistics(m_statsPage->currentMonth()); break;
    default: break;
    }
}

void DesktopMainWindow::refreshHome()
{
    const QString currentMonth = monthKey(QDate::currentDate());
    const QList<Bill> allBills = m_billService.allBills();
    const QList<Bill> monthBills = m_billService.query(currentMonth, -1, -1, QString());
    const MonthlyStatistics statistics = m_statisticsService.monthlyStatistics(
        allBills, m_billService.categories(), currentMonth, 6);

    m_homePage->setOverview(statistics);
    m_homePage->setBudget(m_budget.amount, statistics.expense);
    m_homePage->setRecentBills(m_billService.recentBills(5));
    m_homePage->setMonthBills(monthBills);
}

void DesktopMainWindow::refreshBills()
{
    const QList<Bill> bills = m_billService.query(
        m_billsPage->currentMonth(), m_billsPage->currentTypeFilter(),
        m_billsPage->currentCategoryFilter(), m_billsPage->currentKeyword());
    m_billsPage->setBills(bills);
}

void DesktopMainWindow::refreshStatistics(const QString &yearMonth)
{
    const QString month = yearMonth.isEmpty() ? monthKey(QDate::currentDate()) : yearMonth;
    const MonthlyStatistics statistics = m_statisticsService.monthlyStatistics(
        m_billService.allBills(), m_billService.categories(), month, 6);
    m_statsPage->setStatistics(statistics);
}

void DesktopMainWindow::handleBillSaved(const Bill &bill)
{
    QString error;
    if (!m_billService.addBill(bill, &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }
    m_addPage->resetForm();
    refreshHome();
    refreshBills();
    refreshStatistics(m_statsPage->currentMonth());
    showPage(PageHome);
}

void DesktopMainWindow::handleBillDetail(int billId)
{
    const Bill bill = m_billService.findById(billId);
    if (bill.id < 0)
        return;
    QMessageBox::information(this, QStringLiteral("账单详情"),
                             QStringLiteral("%1 · %2\n金额：%3 ¥%4\n日期：%5\n备注：%6")
                                 .arg(m_billService.categoryName(bill.categoryId),
                                      billTypeText(bill.type),
                                      bill.type == BillType::Income ? QStringLiteral("+") : QStringLiteral("-"),
                                      Theme::money(bill.amount),
                                      bill.date.toString(QStringLiteral("yyyy年M月d日")),
                                      bill.note.isEmpty() ? QStringLiteral("（无备注）") : bill.note));
}

void DesktopMainWindow::handleBillEdit(int billId)
{
    Bill bill = m_billService.findById(billId);
    if (bill.id < 0)
        return;

    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("编辑账单"));
    dialog.resize(380, 260);
    auto *layout = new QVBoxLayout(&dialog);

    auto *amountSpin = new QDoubleSpinBox(&dialog);
    amountSpin->setRange(0.01, 999999.0);
    amountSpin->setDecimals(2);
    amountSpin->setPrefix(QStringLiteral("¥ "));
    amountSpin->setValue(bill.amount);

    auto *categoryCombo = new QComboBox(&dialog);
    const QList<Category> categories = m_billService.categories();
    for (const Category &category : categories) {
        if (category.type != bill.type)
            continue;
        categoryCombo->addItem(category.name, category.id);
    }
    const int currentIndex = categoryCombo->findData(bill.categoryId);
    if (currentIndex >= 0) categoryCombo->setCurrentIndex(currentIndex);

    auto *dateEdit = new QDateEdit(bill.date, &dialog);
    dateEdit->setCalendarPopup(true);
    dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    auto *noteEdit = new QLineEdit(bill.note, &dialog);

    auto *form = new QFormLayout;
    form->addRow(QStringLiteral("金额"), amountSpin);
    form->addRow(QStringLiteral("分类"), categoryCombo);
    form->addRow(QStringLiteral("日期"), dateEdit);
    form->addRow(QStringLiteral("备注"), noteEdit);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;

    bill.amount = amountSpin->value();
    bill.categoryId = categoryCombo->currentData().toInt();
    bill.date = dateEdit->date();
    bill.note = noteEdit->text().trimmed();

    QString error;
    if (!m_billService.updateBill(bill, &error)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), error);
        return;
    }
    refreshHome();
    refreshBills();
    refreshStatistics(m_statsPage->currentMonth());
}

void DesktopMainWindow::handleBillDelete(int billId)
{
    const auto answer = QMessageBox::question(this, QStringLiteral("删除账单"),
                                              QStringLiteral("确定要删除这条账单吗？"),
                                              QMessageBox::Yes | QMessageBox::No,
                                              QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    if (!m_billService.removeBill(billId)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), QStringLiteral("账单不存在或已被删除。"));
        return;
    }
    refreshHome();
    refreshBills();
    refreshStatistics(m_statsPage->currentMonth());
}
