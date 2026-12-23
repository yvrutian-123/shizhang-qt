#include "ui/desktop/DesktopHomePage.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include "ui/Widgets.h"
#include "ui/desktop/Theme.h"

namespace {

QColor sliceColor(int index)
{
    static const QColor colors[] = {
        QColor(0x79, 0xBF, 0xA3), QColor(0xE7, 0x8A, 0x72),
        QColor(0x8F, 0xB6, 0xD9), QColor(0xC9, 0xA7, 0xD6),
        QColor(0xE2, 0xC5, 0x6B), QColor(0x93, 0xC8, 0xA8),
        QColor(0xB8, 0xC1, 0xBC)
    };
    return colors[index % 7];
}

void repolish(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

QFrame *legendRow(const QString &name, double value, double total, const QColor &color,
                  QWidget *parent)
{
    auto *row = new QFrame(parent);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto *dot = new QFrame(row);
    dot->setFixedSize(10, 10);
    dot->setStyleSheet(QStringLiteral("background:%1;border-radius:5px;").arg(color.name()));
    layout->addWidget(dot);

    auto *nameLabel = createLabel(name, nullptr, row);
    nameLabel->setMinimumWidth(48);
    layout->addWidget(nameLabel);
    layout->addStretch();

    const int percent = total > 0.0 ? qRound(value / total * 100.0) : 0;
    layout->addWidget(createLabel(QStringLiteral("%1%").arg(percent), "secondary", row));
    return row;
}

} // namespace

DesktopHomePage::DesktopHomePage(QWidget *parent) : QWidget(parent)
{
    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    // ---------- 欢迎行 ----------
    auto *header = new QHBoxLayout;
    auto *titleLayout = new QVBoxLayout;
    titleLayout->setSpacing(4);
    auto *title = createLabel(QStringLiteral("总览"), nullptr, content);
    title->setProperty("pageTitle", true);
    m_dateLabel = createLabel(QString(), "secondary", content);
    titleLayout->addWidget(title);
    titleLayout->addWidget(m_dateLabel);
    header->addLayout(titleLayout);
    header->addStretch();
    layout->addLayout(header);

    // ---------- 三张 KPI 卡片 ----------
    auto *kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(18);

    const auto makeKpi = [content, kpiRow](const QString &name, const char *role,
                                           QLabel **out) {
        auto *card = new CardWidget(content);
        auto *l = card->contentLayout();
        l->setContentsMargins(20, 18, 20, 18);
        l->addWidget(createLabel(name, "secondary", card));
        auto *value = createLabel(QStringLiteral("¥ 0.00"), role, card);
        value->setProperty("role", role);
        QFont valueFont = value->font();
        valueFont.setPixelSize(28);
        valueFont.setBold(true);
        value->setFont(valueFont);
        repolish(value);
        l->addWidget(value);
        l->addStretch();
        kpiRow->addWidget(card, 1);
        *out = value;
    };
    makeKpi(QStringLiteral("本月收入"), "income", &m_incomeLabel);
    makeKpi(QStringLiteral("本月支出"), "expense", &m_expenseLabel);
    makeKpi(QStringLiteral("本月结余"), nullptr, &m_balanceLabel);
    layout->addLayout(kpiRow);

    // ---------- 趋势 + 分类占比 ----------
    auto *chartRow = new QHBoxLayout;
    chartRow->setSpacing(18);

    auto *trendCard = new CardWidget(content);
    trendCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("收支趋势 · 近半年"), trendCard));
    m_trendChart = new BarChart(trendCard);
    m_trendChart->setMinimumHeight(220);
    trendCard->contentLayout()->addWidget(m_trendChart, 1);
    auto *trendLegend = new QHBoxLayout;
    trendLegend->setSpacing(16);
    auto *incomeDot = new QFrame(trendCard);
    incomeDot->setFixedSize(9, 9);
    incomeDot->setStyleSheet(QStringLiteral("background:#45A879;border-radius:5px;"));
    auto *expenseDot = new QFrame(trendCard);
    expenseDot->setFixedSize(9, 9);
    expenseDot->setStyleSheet(QStringLiteral("background:#E78A72;border-radius:5px;"));
    trendLegend->addWidget(incomeDot);
    trendLegend->addWidget(createLabel(QStringLiteral("收入"), "secondary", trendCard));
    trendLegend->addWidget(expenseDot);
    trendLegend->addWidget(createLabel(QStringLiteral("支出"), "secondary", trendCard));
    trendLegend->addStretch();
    trendCard->contentLayout()->addLayout(trendLegend);
    chartRow->addWidget(trendCard, 2);

    auto *donutCard = new CardWidget(content);
    donutCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("消费分类占比"), donutCard));
    auto *donutBody = new QHBoxLayout;
    m_donutChart = new DonutChart(donutCard);
    m_donutChart->setMinimumWidth(190);
    donutBody->addWidget(m_donutChart, 1);
    m_legendLayout = new QVBoxLayout;
    m_legendLayout->setSpacing(7);
    donutBody->addLayout(m_legendLayout, 1);
    donutCard->contentLayout()->addLayout(donutBody, 1);
    chartRow->addWidget(donutCard, 1);
    layout->addLayout(chartRow, 1);

    // ---------- 最近账单 + 预算/月历 ----------
    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(18);

    auto *recentCard = new CardWidget(content);
    auto *recentHeader = new QHBoxLayout;
    recentHeader->addWidget(createSectionTitle(QStringLiteral("最近账单"), recentCard));
    recentHeader->addStretch();
    auto *allButton = new QPushButton(QStringLiteral("查看全部 →"), recentCard);
    allButton->setProperty("variant", "ghost");
    allButton->setCursor(Qt::PointingHandCursor);
    connect(allButton, &QPushButton::clicked, this, &DesktopHomePage::billsRequested);
    recentHeader->addWidget(allButton);
    recentCard->contentLayout()->addLayout(recentHeader);
    m_recentLayout = new QVBoxLayout;
    m_recentLayout->setSpacing(4);
    recentCard->contentLayout()->addLayout(m_recentLayout, 1);
    bottomRow->addWidget(recentCard, 2);

    auto *sideColumn = new QVBoxLayout;
    sideColumn->setSpacing(18);

    auto *budgetCard = new CardWidget(content);
    auto *budgetHeader = new QHBoxLayout;
    budgetHeader->addWidget(createSectionTitle(QStringLiteral("本月预算"), budgetCard));
    budgetHeader->addStretch();
    m_budgetTotalLabel = createLabel(QStringLiteral("¥ 0.00"), "secondary", budgetCard);
    budgetHeader->addWidget(m_budgetTotalLabel);
    budgetCard->contentLayout()->addLayout(budgetHeader);
    m_budgetBar = new QProgressBar(budgetCard);
    m_budgetBar->setRange(0, 100);
    m_budgetBar->setTextVisible(false);
    m_budgetBar->setFixedHeight(10);
    budgetCard->contentLayout()->addWidget(m_budgetBar);
    auto *budgetFooter = new QHBoxLayout;
    m_budgetUsedLabel = createLabel(QStringLiteral("已用 ¥ 0.00"), "secondary", budgetCard);
    m_budgetPercentLabel = createLabel(QStringLiteral("未设置预算"), "secondary", budgetCard);
    budgetFooter->addWidget(m_budgetUsedLabel);
    budgetFooter->addStretch();
    budgetFooter->addWidget(m_budgetPercentLabel);
    budgetCard->contentLayout()->addLayout(budgetFooter);
    sideColumn->addWidget(budgetCard, 1);

    auto *calendarCard = new CardWidget(content);
    calendarCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("本月日历"), calendarCard));
    m_calendar = new MiniCalendar(calendarCard);
    calendarCard->contentLayout()->addWidget(m_calendar, 1);
    sideColumn->addWidget(calendarCard, 2);

    bottomRow->addLayout(sideColumn, 1);
    layout->addLayout(bottomRow, 1);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setWidget(content);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    content->setAutoFillBackground(false);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(scroll);

    const QDate today = QDate::currentDate();
    m_dateLabel->setText(QLocale(QLocale::Chinese, QLocale::China)
                             .toString(today, QStringLiteral("yyyy年M月d日 dddd")));
}

void DesktopHomePage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
}

void DesktopHomePage::setOverview(const MonthlyStatistics &statistics)
{
    m_incomeLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.income)));
    m_expenseLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.expense)));
    m_balanceLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.balance())));

    QStringList labels;
    QVector<double> income;
    QVector<double> expense;
    for (const TrendPoint &point : statistics.trend) {
        const QDate month = QDate::fromString(point.yearMonth + QStringLiteral("-01"),
                                              QStringLiteral("yyyy-MM-dd"));
        labels << QStringLiteral("%1月").arg(month.month());
        income << point.income;
        expense << point.expense;
    }
    m_trendChart->setData(labels, income, expense);

    QVector<DonutChart::Slice> slices;
    double total = 0.0;
    for (const CategoryStat &stat : statistics.categoryExpenses)
        total += stat.amount;
    for (int i = 0; i < statistics.categoryExpenses.size(); ++i) {
        const CategoryStat &stat = statistics.categoryExpenses.at(i);
        DonutChart::Slice slice;
        slice.label = stat.categoryName;
        slice.value = stat.amount;
        slice.color = sliceColor(i);
        slices << slice;
    }
    m_donutChart->setData(slices, total, QStringLiteral("总支出"));

    while (QLayoutItem *item = m_legendLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int i = 0; i < qMin(5, slices.size()); ++i) {
        const DonutChart::Slice &slice = slices.at(i);
        m_legendLayout->addWidget(legendRow(slice.label, slice.value, total, slice.color, this));
    }
    if (slices.isEmpty())
        m_legendLayout->addWidget(createLabel(QStringLiteral("暂无支出数据"), "empty", this));
}

void DesktopHomePage::setBudget(double budgetAmount, double usedAmount)
{
    m_budgetTotalLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(budgetAmount)));
    m_budgetUsedLabel->setText(QStringLiteral("已用 ¥ %1").arg(Theme::money(usedAmount)));

    if (budgetAmount <= 0.0) {
        m_budgetBar->setValue(0);
        m_budgetPercentLabel->setText(QStringLiteral("未设置预算"));
        return;
    }

    const double percent = usedAmount / budgetAmount * 100.0;
    m_budgetBar->setValue(qBound(0, qRound(percent), 100));
    const bool over = percent > 100.0;
    m_budgetBar->setProperty("over", over);
    repolish(m_budgetBar);
    m_budgetPercentLabel->setProperty("role", over ? "expense" : "secondary");
    repolish(m_budgetPercentLabel);
    m_budgetPercentLabel->setText(over ? QStringLiteral("已超支 %1%").arg(qRound(percent - 100.0))
                                       : QStringLiteral("已使用 %1%").arg(qRound(percent)));
}

void DesktopHomePage::setRecentBills(const QList<Bill> &bills)
{
    while (QLayoutItem *item = m_recentLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    if (bills.isEmpty()) {
        m_recentLayout->addWidget(createLabel(QStringLiteral("还没有账单记录，点击右上角记一笔开始吧"),
                                              "empty", this));
        return;
    }
    for (const Bill &bill : bills) {
        m_recentLayout->addWidget(new BillRow(bill, categoryById(m_categories, bill.categoryId),
                                              false, this));
    }
}

void DesktopHomePage::setMonthBills(const QList<Bill> &bills)
{
    QMap<int, double> daily;
    for (const Bill &bill : bills) {
        if (bill.type == BillType::Expense)
            daily[bill.date.day()] += bill.amount;
    }
    const QDate today = QDate::currentDate();
    m_calendar->setMonth(today.year(), today.month(), daily);
}
