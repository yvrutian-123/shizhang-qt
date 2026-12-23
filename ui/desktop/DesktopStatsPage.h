#pragma once

#include <QDate>
#include <QWidget>

#include "models/Statistics.h"
#include "ui/desktop/DesktopCharts.h"

class QLabel;
class QVBoxLayout;

// 桌面端统计页：分类占比 + 消费排行 + 近半年趋势
class DesktopStatsPage : public QWidget
{
    Q_OBJECT
public:
    explicit DesktopStatsPage(QWidget *parent = nullptr);

    void setStatistics(const MonthlyStatistics &statistics);
    QString currentMonth() const;

signals:
    void monthChanged(const QString &yearMonth);

private:
    void shiftMonth(int delta);
    void updateMonthLabel();

    QDate m_month = QDate::currentDate();
    MonthlyStatistics m_statistics;
    QLabel *m_monthLabel = nullptr;
    QLabel *m_incomeLabel = nullptr;
    QLabel *m_expenseLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QVBoxLayout *m_rankingLayout = nullptr;
    QVBoxLayout *m_legendLayout = nullptr;
    DonutChart *m_donutChart = nullptr;
    BarChart *m_trendChart = nullptr;
};
