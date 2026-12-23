#include "ui/HomePage.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QTime>
#include <QVBoxLayout>

#include "ui/Widgets.h"

namespace {

// 根据当前时间返回问候语
QString greetingText()
{
    const int hour = QTime::currentTime().hour();
    QString prefix;
    if (hour >= 5 && hour < 11)
        prefix = QStringLiteral("早上好");
    else if (hour >= 11 && hour < 13)
        prefix = QStringLiteral("中午好");
    else if (hour >= 13 && hour < 18)
        prefix = QStringLiteral("下午好");
    else
        prefix = QStringLiteral("晚上好");
    return QStringLiteral("%1，欢迎使用拾账").arg(prefix);
}

void repolish(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

} // namespace

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(16, 18, 16, 20);
    layout->setSpacing(14);

    // ---------- 顶部欢迎区域 ----------
    m_greetingLabel = createLabel(greetingText(), nullptr, content);
    m_greetingLabel->setProperty("pageTitle", true);
    m_dateLabel = createLabel(QString(), "secondary", content);

    layout->addWidget(m_greetingLabel);
    layout->addWidget(m_dateLabel);
    layout->addSpacing(2);

    // ---------- 本月财务概览 ----------
    auto *overviewCard = new CardWidget(content);
    auto *overviewLayout = overviewCard->contentLayout();
    overviewLayout->addWidget(createLabel(QStringLiteral("本月结余"), "secondary", overviewCard));

    m_balanceLabel = createLabel(QStringLiteral("¥ 0.00"), "hero", overviewCard);
    overviewLayout->addWidget(m_balanceLabel);
    overviewLayout->addWidget(createDivider(overviewCard));

    auto *amountRow = new QHBoxLayout;
    amountRow->setSpacing(12);
    const auto createColumn = [overviewCard](const QString &title, const char *role,
                                             QLabel **valueLabel) {
        auto *column = new QVBoxLayout;
        column->setSpacing(4);
        column->addWidget(createLabel(title, "secondary", overviewCard));
        auto *value = createLabel(QStringLiteral("¥ 0.00"), role, overviewCard);
        column->addWidget(value);
        *valueLabel = value;
        return column;
    };
    amountRow->addLayout(createColumn(QStringLiteral("本月收入"), "income", &m_incomeLabel));
    amountRow->addLayout(createColumn(QStringLiteral("本月支出"), "expense", &m_expenseLabel));
    overviewLayout->addLayout(amountRow);
    layout->addWidget(overviewCard);

    // ---------- 预算使用 ----------
    auto *budgetCard = new CardWidget(content);
    auto *budgetLayout = budgetCard->contentLayout();

    auto *budgetHeader = new QHBoxLayout;
    budgetHeader->addWidget(createSectionTitle(QStringLiteral("本月预算"), budgetCard));
    budgetHeader->addStretch();
    m_budgetTotalLabel = createLabel(QStringLiteral("¥ 0.00"), "secondary", budgetCard);
    budgetHeader->addWidget(m_budgetTotalLabel);
    budgetLayout->addLayout(budgetHeader);

    m_budgetBar = new QProgressBar(budgetCard);
    m_budgetBar->setRange(0, 100);
    m_budgetBar->setValue(0);
    m_budgetBar->setTextVisible(false);
    budgetLayout->addWidget(m_budgetBar);

    auto *budgetFooter = new QHBoxLayout;
    m_budgetUsedLabel = createLabel(QStringLiteral("已用 ¥ 0.00"), "secondary", budgetCard);
    m_budgetPercentLabel = createLabel(QStringLiteral("0%"), "secondary", budgetCard);
    budgetFooter->addWidget(m_budgetUsedLabel);
    budgetFooter->addStretch();
    budgetFooter->addWidget(m_budgetPercentLabel);
    budgetLayout->addLayout(budgetFooter);
    layout->addWidget(budgetCard);

    // ---------- 最近账单 ----------
    auto *recentCard = new CardWidget(content);
    auto *recentCardLayout = recentCard->contentLayout();

    auto *recentHeader = new QHBoxLayout;
    recentHeader->addWidget(createSectionTitle(QStringLiteral("最近账单"), recentCard));
    recentHeader->addStretch();
    auto *allButton = new QPushButton(QStringLiteral("查看全部"), recentCard);
    allButton->setProperty("variant", "ghost");
    allButton->setCursor(Qt::PointingHandCursor);
    connect(allButton, &QPushButton::clicked, this, &HomePage::billsRequested);
    recentHeader->addWidget(allButton);
    recentCardLayout->addLayout(recentHeader);

    m_recentLayout = new QVBoxLayout;
    m_recentLayout->setContentsMargins(0, 0, 0, 0);
    m_recentLayout->setSpacing(2);
    recentCardLayout->addLayout(m_recentLayout);
    layout->addWidget(recentCard);

    // ---------- 快捷记账 ----------
    auto *addButton = new QPushButton(QStringLiteral("＋ 记一笔"), content);
    addButton->setProperty("variant", "primary");
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setMinimumHeight(48);
    connect(addButton, &QPushButton::clicked, this, &HomePage::quickAddRequested);
    layout->addWidget(addButton);

    layout->addStretch();
    root->addWidget(createPageScroll(content, this));

    setOverview(MonthlyStatistics());
}

void HomePage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
}

void HomePage::setOverview(const MonthlyStatistics &statistics)
{
    // 每次刷新时重新计算问候语与日期，跨天使用也不会过时
    m_greetingLabel->setText(greetingText());
    const QDate today = QDate::currentDate();
    m_dateLabel->setText(QLocale(QLocale::Chinese, QLocale::China)
                             .toString(today, QStringLiteral("M月d日 dddd")));

    m_balanceLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(statistics.balance())));
    m_incomeLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(statistics.income)));
    m_expenseLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(statistics.expense)));
}

void HomePage::setBudget(double budgetAmount, double usedAmount)
{
    m_budgetTotalLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(budgetAmount)));
    m_budgetUsedLabel->setText(QStringLiteral("已用 ¥ %1").arg(formatAmount(usedAmount)));

    if (budgetAmount <= 0.0) {
        m_budgetBar->setValue(0);
        m_budgetBar->setProperty("over", false);
        m_budgetPercentLabel->setText(QStringLiteral("未设置预算"));
        repolish(m_budgetBar);
        return;
    }

    const double percent = usedAmount / budgetAmount * 100.0;
    m_budgetBar->setValue(qBound(0, qRound(percent), 100));

    const bool over = percent > 100.0;
    m_budgetBar->setProperty("over", over);
    repolish(m_budgetBar);

    m_budgetPercentLabel->setText(over
                                      ? QStringLiteral("已超支 %1%").arg(qRound(percent - 100.0))
                                      : QStringLiteral("已使用 %1%").arg(qRound(percent)));
    m_budgetPercentLabel->setProperty("role", over ? "expense" : "secondary");
    repolish(m_budgetPercentLabel);
}

void HomePage::setRecentBills(const QList<Bill> &bills)
{
    rebuildRecentBills(bills);
}

void HomePage::rebuildRecentBills(const QList<Bill> &bills)
{
    while (QLayoutItem *item = m_recentLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    if (bills.isEmpty()) {
        m_recentLayout->addWidget(
            createLabel(QStringLiteral("还没有账单记录"), "empty", this));
        return;
    }

    for (const Bill &bill : bills)
        m_recentLayout->addWidget(new BillRow(bill, categoryById(m_categories, bill.categoryId),
                                              false, this));
}

