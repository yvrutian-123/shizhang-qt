#include "ui/desktop/DesktopStatsPage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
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

QFrame *legendRow(const QString &name, double amount, double total, const QColor &color,
                  QWidget *parent)
{
    auto *row = new QFrame(parent);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    auto *dot = new QFrame(row);
    dot->setFixedSize(9, 9);
    dot->setStyleSheet(QStringLiteral("background:%1;border-radius:5px;").arg(color.name()));
    layout->addWidget(dot);
    auto *nameLabel = createLabel(name, nullptr, row);
    nameLabel->setMinimumWidth(52);
    layout->addWidget(nameLabel);
    layout->addStretch();
    layout->addWidget(createLabel(QStringLiteral("¥%1").arg(Theme::money(amount)), "section", row));
    layout->addWidget(createLabel(QStringLiteral("%1%").arg(
                                     total > 0.0 ? qRound(amount / total * 100.0) : 0),
                                  "secondary", row));
    return row;
}

} // namespace

DesktopStatsPage::DesktopStatsPage(QWidget *parent) : QWidget(parent)
{
    m_month = QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);

    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    auto *header = new QHBoxLayout;
    auto *title = createLabel(QStringLiteral("数据统计"), nullptr, content);
    title->setProperty("pageTitle", true);
    header->addWidget(title);
    header->addStretch();

    auto *prev = new QPushButton(QStringLiteral("‹"), content);
    auto *next = new QPushButton(QStringLiteral("›"), content);
    for (QPushButton *button : {prev, next}) {
        button->setProperty("variant", "month");
        button->setCursor(Qt::PointingHandCursor);
    }
    m_monthLabel = createLabel(QString(), "section", content);
    m_monthLabel->setMinimumWidth(100);
    m_monthLabel->setAlignment(Qt::AlignCenter);
    header->addWidget(prev);
    header->addWidget(m_monthLabel);
    header->addWidget(next);
    layout->addLayout(header);

    connect(prev, &QPushButton::clicked, this, [this] { shiftMonth(-1); });
    connect(next, &QPushButton::clicked, this, [this] { shiftMonth(1); });

    // ---------- KPI ----------
    auto *kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(18);
    const auto makeKpi = [content, kpiRow](const QString &name, const char *role, QLabel **out) {
        auto *card = new CardWidget(content);
        auto *l = card->contentLayout();
        l->setContentsMargins(20, 16, 20, 16);
        l->addWidget(createLabel(name, "secondary", card));
        auto *value = createLabel(QStringLiteral("¥ 0.00"), role, card);
        QFont font = value->font();
        font.setPixelSize(26);
        font.setBold(true);
        value->setFont(font);
        l->addWidget(value);
        *out = value;
        kpiRow->addWidget(card, 1);
    };
    makeKpi(QStringLiteral("本月收入"), "income", &m_incomeLabel);
    makeKpi(QStringLiteral("本月支出"), "expense", &m_expenseLabel);
    makeKpi(QStringLiteral("本月结余"), nullptr, &m_balanceLabel);
    layout->addLayout(kpiRow);

    // ---------- 分类占比 + 排行 ----------
    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(18);

    auto *donutCard = new CardWidget(content);
    donutCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("消费分类占比"), donutCard));
    auto *donutBody = new QHBoxLayout;
    m_donutChart = new DonutChart(donutCard);
    m_donutChart->setMinimumWidth(200);
    donutBody->addWidget(m_donutChart, 1);
    m_legendLayout = new QVBoxLayout;
    m_legendLayout->setSpacing(8);
    donutBody->addLayout(m_legendLayout, 1);
    donutCard->contentLayout()->addLayout(donutBody, 1);
    topRow->addWidget(donutCard, 1);

    auto *rankCard = new CardWidget(content);
    rankCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("消费排行 TOP 5"), rankCard));
    m_rankingLayout = new QVBoxLayout;
    m_rankingLayout->setSpacing(12);
    rankCard->contentLayout()->addLayout(m_rankingLayout, 1);
    topRow->addWidget(rankCard, 1);
    layout->addLayout(topRow, 1);

    // ---------- 半年趋势 ----------
    auto *trendCard = new CardWidget(content);
    trendCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("近半年收支趋势"), trendCard));
    m_trendChart = new BarChart(trendCard);
    m_trendChart->setMinimumHeight(240);
    trendCard->contentLayout()->addWidget(m_trendChart, 1);
    layout->addWidget(trendCard, 1);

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

    updateMonthLabel();
}

void DesktopStatsPage::setStatistics(const MonthlyStatistics &statistics)
{
    m_statistics = statistics;
    const QDate parsed = QDate::fromString(statistics.yearMonth + QStringLiteral("-01"),
                                           QStringLiteral("yyyy-MM-dd"));
    if (parsed.isValid())
        m_month = parsed;
    updateMonthLabel();

    m_incomeLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.income)));
    m_expenseLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.expense)));
    m_balanceLabel->setText(QStringLiteral("¥ %1").arg(Theme::money(statistics.balance())));

    // 趋势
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

    // 分类占比
    double total = 0.0;
    for (const CategoryStat &stat : statistics.categoryExpenses)
        total += stat.amount;
    QVector<DonutChart::Slice> slices;
    for (int i = 0; i < statistics.categoryExpenses.size(); ++i) {
        const CategoryStat &stat = statistics.categoryExpenses.at(i);
        DonutChart::Slice slice;
        slice.label = stat.categoryName;
        slice.value = stat.amount;
        slice.color = sliceColor(i);
        slices << slice;
    }
    m_donutChart->setData(slices, total, QStringLiteral("本月总支出"));

    while (QLayoutItem *item = m_legendLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int i = 0; i < qMin(5, slices.size()); ++i)
        m_legendLayout->addWidget(legendRow(slices.at(i).label, slices.at(i).value,
                                            total, slices.at(i).color, this));
    if (slices.isEmpty())
        m_legendLayout->addWidget(createLabel(QStringLiteral("暂无支出数据"), "empty", this));

    // 消费排行
    while (QLayoutItem *item = m_rankingLayout->takeAt(0)) {
        delete item->widget();
        delete item->layout();
        delete item;
    }
    if (statistics.categoryExpenses.isEmpty()) {
        m_rankingLayout->addWidget(createLabel(QStringLiteral("本月还没有支出记录"), "empty", this));
        return;
    }
    const double maxAmount = statistics.categoryExpenses.first().amount;
    for (int i = 0; i < qMin(5, statistics.categoryExpenses.size()); ++i) {
        const CategoryStat &stat = statistics.categoryExpenses.at(i);
        auto *row = new QWidget(this);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(6);
        auto *top = new QHBoxLayout;
        auto *rank = createLabel(QString::number(i + 1), "secondary", row);
        rank->setFixedWidth(18);
        top->addWidget(rank);
        top->addWidget(createLabel(stat.categoryName, nullptr, row));
        top->addStretch();
        top->addWidget(createLabel(QStringLiteral("¥ %1").arg(Theme::money(stat.amount)),
                                   "expense", row));
        rowLayout->addLayout(top);
        auto *bar = new QProgressBar(row);
        bar->setRange(0, 100);
        bar->setValue(maxAmount > 0.0 ? qRound(stat.amount / maxAmount * 100.0) : 0);
        bar->setTextVisible(false);
        bar->setFixedHeight(7);
        rowLayout->addWidget(bar);
        m_rankingLayout->addWidget(row);
    }
}

QString DesktopStatsPage::currentMonth() const { return monthKey(m_month); }

void DesktopStatsPage::shiftMonth(int delta)
{
    m_month = m_month.addMonths(delta);
    updateMonthLabel();
    emit monthChanged(monthKey(m_month));
}

void DesktopStatsPage::updateMonthLabel()
{
    m_monthLabel->setText(QStringLiteral("%1年%2月").arg(m_month.year()).arg(m_month.month()));
}
