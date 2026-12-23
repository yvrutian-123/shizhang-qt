#pragma once

#include <QColor>
#include <QMap>
#include <QStringList>
#include <QVector>
#include <QWidget>

// 桌面端自绘图表：不依赖 Qt Charts，浅色/深色主题由 Theme 提供语义色。

class DonutChart : public QWidget
{
    Q_OBJECT
public:
    struct Slice {
        QString label;
        double value = 0.0;
        QColor color;
    };

    explicit DonutChart(QWidget *parent = nullptr);

    void setData(const QVector<Slice> &slices, double centerValue,
                 const QString &centerCaption);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<Slice> m_slices;
    double m_centerValue = 0.0;
    QString m_centerCaption;
};

class BarChart : public QWidget
{
    Q_OBJECT
public:
    explicit BarChart(QWidget *parent = nullptr);

    void setData(const QStringList &labels, const QVector<double> &income,
                 const QVector<double> &expense);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QVector<double> m_income;
    QVector<double> m_expense;
};

// 迷你月历：把当月每日支出画成小圆点，今日高亮
class MiniCalendar : public QWidget
{
    Q_OBJECT
public:
    explicit MiniCalendar(QWidget *parent = nullptr);

    void setMonth(int year, int month, const QMap<int, double> &dailyExpense);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_year = 2026;
    int m_month = 1;
    QMap<int, double> m_daily;
};
