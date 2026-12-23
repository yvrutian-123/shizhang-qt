#include "ui/StatisticsPage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

#include "ui/Widgets.h"

#ifdef SHIZHANG_HAS_CHARTS
#include <QAbstractAxis>
#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QLegend>
#include <QPieSeries>
#include <QPieSlice>
#include <QValueAxis>
#endif

namespace {

// 图表配色（与 main.qss 主题一致）
const char *kChartColors[] = {"#79BFA3", "#E78A72", "#8FB6D9", "#C9A7D6",
                              "#E2C56B", "#93C8A8", "#B8C1BC"};

QWidget *createChartPlaceholder(const QString &text, QWidget *parent)
{
    auto *frame = new QFrame(parent);
    frame->setProperty("placeholder", true);
    frame->setMinimumHeight(200);
    auto *layout = new QVBoxLayout(frame);
    auto *label = new QLabel(text, frame);
    label->setProperty("role", "secondary");
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    layout->addWidget(label);
    return frame;
}

} // namespace

StatisticsPage::StatisticsPage(QWidget *parent)
    : QWidget(parent)
{
    m_month = QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    buildUi();
    updateSummary();
    rebuildRanking();
    updateCharts();
}

void StatisticsPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(16, 18, 16, 20);
    layout->setSpacing(14);

    // ---------- 标题 ----------
    auto *title = createLabel(QStringLiteral("数据统计"), nullptr, content);
    title->setProperty("pageTitle", true);
    layout->addWidget(title);

    // ---------- 月份选择 ----------
    auto *monthRow = new QHBoxLayout;
    monthRow->setSpacing(8);
    auto *prevButton = new QPushButton(QStringLiteral("‹"), content);
    prevButton->setProperty("variant", "month");
    prevButton->setCursor(Qt::PointingHandCursor);
    auto *nextButton = new QPushButton(QStringLiteral("›"), content);
    nextButton->setProperty("variant", "month");
    nextButton->setCursor(Qt::PointingHandCursor);
    m_monthLabel = createLabel(QString(), "section", content);
    m_monthLabel->setAlignment(Qt::AlignCenter);

    monthRow->addWidget(prevButton);
    monthRow->addStretch();
    monthRow->addWidget(m_monthLabel);
    monthRow->addStretch();
    monthRow->addWidget(nextButton);
    layout->addLayout(monthRow);

    connect(prevButton, &QPushButton::clicked, this, [this] { shiftMonth(-1); });
    connect(nextButton, &QPushButton::clicked, this, [this] { shiftMonth(1); });

    // ---------- 本月概览 ----------
    auto *overviewCard = new CardWidget(content);
    auto *overviewLayout = new QHBoxLayout;
    overviewLayout->setSpacing(10);

    const auto createColumn = [overviewCard](const QString &titleText, const char *role,
                                             QLabel **valueLabel) {
        auto *column = new QVBoxLayout;
        column->setSpacing(4);
        column->addWidget(createLabel(titleText, "secondary", overviewCard));
        auto *value = createLabel(QStringLiteral("¥ 0.00"), role, overviewCard);
        column->addWidget(value);
        *valueLabel = value;
        return column;
    };
    overviewLayout->addLayout(createColumn(QStringLiteral("收入"), "income", &m_incomeLabel));
    overviewLayout->addLayout(createColumn(QStringLiteral("支出"), "expense", &m_expenseLabel));
    overviewLayout->addLayout(createColumn(QStringLiteral("结余"), nullptr, &m_balanceLabel));
    overviewCard->contentLayout()->addLayout(overviewLayout);
    layout->addWidget(overviewCard);

    // ---------- 分类占比 ----------
    auto *pieCard = new CardWidget(content);
    pieCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("消费分类占比"), pieCard));
    m_pieArea = createPieArea(pieCard);
    pieCard->contentLayout()->addWidget(m_pieArea);
    layout->addWidget(pieCard);

    // ---------- 收支趋势 ----------
    auto *trendCard = new CardWidget(content);
    trendCard->contentLayout()->addWidget(
        createSectionTitle(QStringLiteral("近半年收支趋势"), trendCard));
    m_trendArea = createTrendArea(trendCard);
    trendCard->contentLayout()->addWidget(m_trendArea);
    layout->addWidget(trendCard);

    // ---------- 消费排行 ----------
    auto *rankingCard = new CardWidget(content);
    rankingCard->contentLayout()->addWidget(
        createSectionTitle(QStringLiteral("消费排行"), rankingCard));
    m_rankingLayout = new QVBoxLayout;
    m_rankingLayout->setContentsMargins(0, 2, 0, 0);
    m_rankingLayout->setSpacing(12);
    rankingCard->contentLayout()->addLayout(m_rankingLayout);
    layout->addWidget(rankingCard);

    layout->addStretch();
    root->addWidget(createPageScroll(content, this));

    updateMonthLabel();
}

QWidget *StatisticsPage::createPieArea(QWidget *parent)
{
#ifdef SHIZHANG_HAS_CHARTS
    auto *chart = new QChart;
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setLabelColor(QColor(0x92, 0x9D, 0x96));
    chart->legend()->setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 8));

    auto *view = new QChartView(chart, parent);
    view->setRenderHint(QPainter::Antialiasing);
    view->setFrameShape(QFrame::NoFrame);
    view->setStyleSheet(QStringLiteral("background: transparent;"));
    view->setFixedHeight(240);
    return view;
#else
    return createChartPlaceholder(QStringLiteral("分类占比图表区域\n（当前环境未启用 Qt Charts，"
                                                 "图表模块接口已预留）"),
                                  parent);
#endif
}

QWidget *StatisticsPage::createTrendArea(QWidget *parent)
{
#ifdef SHIZHANG_HAS_CHARTS
    auto *chart = new QChart;
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setLabelColor(QColor(0x92, 0x9D, 0x96));
    chart->legend()->setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 8));

    auto *view = new QChartView(chart, parent);
    view->setRenderHint(QPainter::Antialiasing);
    view->setFrameShape(QFrame::NoFrame);
    view->setStyleSheet(QStringLiteral("background: transparent;"));
    view->setFixedHeight(230);
    return view;
#else
    return createChartPlaceholder(QStringLiteral("收支趋势图表区域\n（当前环境未启用 Qt Charts，"
                                                 "图表模块接口已预留）"),
                                  parent);
#endif
}

void StatisticsPage::setStatistics(const MonthlyStatistics &statistics)
{
    m_statistics = statistics;

    const QDate parsed = QDate::fromString(statistics.yearMonth + QStringLiteral("-01"),
                                           QStringLiteral("yyyy-MM-dd"));
    if (parsed.isValid())
        m_month = parsed;

    updateMonthLabel();
    updateSummary();
    rebuildRanking();
    updateCharts();
}

QString StatisticsPage::currentMonth() const
{
    return monthKey(m_month);
}

void StatisticsPage::shiftMonth(int delta)
{
    m_month = m_month.addMonths(delta);
    updateMonthLabel();
    emit monthChanged(monthKey(m_month));
}

void StatisticsPage::updateMonthLabel()
{
    m_monthLabel->setText(QStringLiteral("%1年%2月").arg(m_month.year()).arg(m_month.month()));
}

void StatisticsPage::updateSummary()
{
    m_incomeLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(m_statistics.income)));
    m_expenseLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(m_statistics.expense)));
    m_balanceLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(m_statistics.balance())));
}

void StatisticsPage::rebuildRanking()
{
    while (QLayoutItem *item = m_rankingLayout->takeAt(0)) {
        delete item->widget();
        delete item->layout();
        delete item;
    }

    if (m_statistics.categoryExpenses.isEmpty()) {
        m_rankingLayout->addWidget(
            createLabel(QStringLiteral("本月还没有支出记录"), "empty", this));
        return;
    }

    const double maxAmount = m_statistics.categoryExpenses.first().amount;
    const int count = qMin(5, m_statistics.categoryExpenses.size());

    for (int i = 0; i < count; ++i) {
        const CategoryStat &stat = m_statistics.categoryExpenses.at(i);

        auto *row = new QWidget(this);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(6);

        auto *topLayout = new QHBoxLayout;
        topLayout->setSpacing(8);
        auto *rank = createLabel(QString::number(i + 1), "secondary", row);
        rank->setFixedWidth(16);
        auto *name = createLabel(stat.categoryName, nullptr, row);
        auto *amount = createLabel(QStringLiteral("¥ %1").arg(formatAmount(stat.amount)),
                                   "expense", row);
        topLayout->addWidget(rank);
        topLayout->addWidget(name);
        topLayout->addStretch();
        topLayout->addWidget(amount);
        rowLayout->addLayout(topLayout);

        auto *bar = new QProgressBar(row);
        bar->setRange(0, 100);
        bar->setValue(maxAmount > 0.0 ? qRound(stat.amount / maxAmount * 100.0) : 0);
        bar->setTextVisible(false);
        bar->setFixedHeight(6);
        rowLayout->addWidget(bar);

        m_rankingLayout->addWidget(row);
    }
}

void StatisticsPage::updateCharts()
{
#ifdef SHIZHANG_HAS_CHARTS
    // ---------- 饼图：分类占比 ----------
    if (auto *pieView = qobject_cast<QChartView *>(m_pieArea)) {
        QChart *chart = pieView->chart();
        chart->removeAllSeries();

        auto *series = new QPieSeries(chart);
        double total = 0.0;
        for (const CategoryStat &stat : m_statistics.categoryExpenses)
            total += stat.amount;

        if (total <= 0.0) {
            QPieSlice *slice = series->append(QStringLiteral("暂无数据"), 1.0);
            slice->setColor(QColor(0xE6, 0xEC, 0xE8));
            slice->setLabelVisible(false);
        } else {
            int colorIndex = 0;
            for (const CategoryStat &stat : m_statistics.categoryExpenses) {
                const int percent = qRound(stat.amount / total * 100.0);
                QPieSlice *slice = series->append(
                    QStringLiteral("%1 %2%").arg(stat.categoryName).arg(percent), stat.amount);
                slice->setColor(QColor(QLatin1String(kChartColors[colorIndex % 7])));
                slice->setBorderColor(Qt::white);
                slice->setBorderWidth(2);
                slice->setLabelVisible(false);
                ++colorIndex;
            }
        }

        chart->addSeries(series);
    }

    // ---------- 柱状图：近半年收支 ----------
    if (auto *trendView = qobject_cast<QChartView *>(m_trendArea)) {
        QChart *chart = trendView->chart();
        chart->removeAllSeries();

        // 重新创建坐标轴，避免多次刷新后坐标轴叠加
        const QList<QAbstractAxis *> oldAxes = chart->axes();
        for (QAbstractAxis *axis : oldAxes) {
            chart->removeAxis(axis);
            delete axis;
        }

        auto *incomeSet = new QBarSet(QStringLiteral("收入"));
        incomeSet->setColor(QColor(0x45, 0xA8, 0x79));
        incomeSet->setBorderColor(Qt::transparent);
        auto *expenseSet = new QBarSet(QStringLiteral("支出"));
        expenseSet->setColor(QColor(0xE7, 0x8A, 0x72));
        expenseSet->setBorderColor(Qt::transparent);

        double maxValue = 0.0;
        QStringList categories;
        for (const TrendPoint &point : m_statistics.trend) {
            *incomeSet << point.income;
            *expenseSet << point.expense;
            maxValue = qMax(maxValue, qMax(point.income, point.expense));

            const QDate month = QDate::fromString(point.yearMonth + QStringLiteral("-01"),
                                                  QStringLiteral("yyyy-MM-dd"));
            categories << QStringLiteral("%1月").arg(month.month());
        }

        auto *series = new QBarSeries(chart);
        series->append(incomeSet);
        series->append(expenseSet);
        chart->addSeries(series);

        auto *axisX = new QBarCategoryAxis(chart);
        axisX->append(categories);
        axisX->setLabelsColor(QColor(0x92, 0x9D, 0x96));
        axisX->setGridLineVisible(false);
        axisX->setLabelsFont(QFont(QStringLiteral("Microsoft YaHei UI"), 8));
        chart->addAxis(axisX, Qt::AlignBottom);
        series->attachAxis(axisX);

        auto *axisY = new QValueAxis(chart);
        axisY->setRange(0.0, maxValue > 0.0 ? maxValue * 1.2 : 100.0);
        axisY->setLabelFormat(QStringLiteral("%.0f"));
        axisY->setLabelsColor(QColor(0x92, 0x9D, 0x96));
        axisY->setGridLineColor(QColor(0xED, 0xF2, 0xEE));
        axisY->setLineVisible(false);
        axisY->setLabelsFont(QFont(QStringLiteral("Microsoft YaHei UI"), 8));
        chart->addAxis(axisY, Qt::AlignLeft);
        series->attachAxis(axisY);
    }
#endif
}
