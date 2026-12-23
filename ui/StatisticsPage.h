#pragma once

#include <QDate>
#include <QWidget>

#include "models/Statistics.h"

class QLabel;
class QVBoxLayout;

// 统计页：本月概览、分类占比（饼图）、收支趋势（柱状图）、消费排行
// 若编译环境没有 Qt Charts，图表位置会显示占位区域，其余功能不受影响。
class StatisticsPage : public QWidget
{
    Q_OBJECT
public:
    explicit StatisticsPage(QWidget *parent = nullptr);

    void setStatistics(const MonthlyStatistics &statistics);
    QString currentMonth() const;

signals:
    void monthChanged(const QString &yearMonth);

private:
    void buildUi();
    void shiftMonth(int delta);
    void updateMonthLabel();
    void updateSummary();
    void rebuildRanking();
    void updateCharts();

    // 创建图表区域：有 Qt Charts 时返回 QChartView，否则返回占位 QFrame
    QWidget *createPieArea(QWidget *parent);
    QWidget *createTrendArea(QWidget *parent);

    MonthlyStatistics m_statistics;
    QDate m_month = QDate::currentDate();

    QLabel *m_monthLabel = nullptr;
    QLabel *m_incomeLabel = nullptr;
    QLabel *m_expenseLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QVBoxLayout *m_rankingLayout = nullptr;
    QWidget *m_pieArea = nullptr;
    QWidget *m_trendArea = nullptr;
};
