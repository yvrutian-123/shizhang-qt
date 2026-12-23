#include "ui/desktop/DesktopCharts.h"

#include <QDate>
#include <QDebug>
#include <QFont>
#include <QPainter>
#include <QPen>

#include "ui/desktop/Theme.h"
#include "ui/Widgets.h"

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

} // namespace

// ------------------------------- DonutChart --------------------------------

DonutChart::DonutChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(220);
}

void DonutChart::setData(const QVector<Slice> &slices, double centerValue,
                         const QString &centerCaption)
{
    m_slices = slices;
    m_centerValue = centerValue;
    m_centerCaption = centerCaption;
    update();
}

void DonutChart::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const int side = qMin(width() - 12, height() - 12);
    if (side <= 20)
        return;

    const QRectF ringRect((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    const qreal penWidth = qMax(14.0, side * 0.13);
    const QRectF arcRect = ringRect.adjusted(penWidth / 2, penWidth / 2,
                                             -penWidth / 2, -penWidth / 2);

    painter.setPen(QPen(Theme::grid(), penWidth, Qt::SolidLine, Qt::FlatCap));
    painter.drawEllipse(arcRect);

    double total = 0.0;
    for (const Slice &slice : m_slices)
        total += qMax(0.0, slice.value);

    if (total > 0.0) {
        qreal start = -90.0;
        for (int i = 0; i < m_slices.size(); ++i) {
            const double value = qMax(0.0, m_slices.at(i).value);
            if (value <= 0.0)
                continue;
            const qreal span = static_cast<qreal>(value / total * 360.0);
            QPen pen(m_slices.at(i).color.isValid() ? m_slices.at(i).color : sliceColor(i),
                     penWidth, Qt::SolidLine, Qt::FlatCap);
            painter.setPen(pen);
            painter.drawArc(arcRect, start * 16, span * 16);
            start += span;
        }
    }

    // 环内文字分上下两区绘制，避免金额与说明叠在同一中心造成"被遮住一半"
    const qreal inner = (side - 2 * penWidth) / 2.0;
    const qreal cx = ringRect.center().x();
    const qreal cy = ringRect.center().y();
    const QRectF amountRect(cx - inner * 0.95, cy - inner * 0.66,
                            inner * 1.90, inner * 0.78);
    const QRectF captionRect(cx - inner * 0.95, cy + inner * 0.18,
                             inner * 1.90, inner * 0.52);

    QFont amountFont = font();
    amountFont.setPixelSize(qMax(13, int(inner * 0.30)));
    amountFont.setBold(true);
    painter.setFont(amountFont);
    painter.setPen(Theme::text());
    painter.drawText(amountRect, Qt::AlignCenter,
                     QStringLiteral("¥ %1").arg(Theme::money(m_centerValue)));

    QFont captionFont = font();
    captionFont.setPixelSize(qMax(9, int(inner * 0.17)));
    painter.setFont(captionFont);
    painter.setPen(Theme::muted());
    painter.drawText(captionRect, Qt::AlignCenter, m_centerCaption);
}

// ------------------------------- BarChart ----------------------------------

BarChart::BarChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(220);
}

void BarChart::setData(const QStringList &labels, const QVector<double> &income,
                       const QVector<double> &expense)
{
    m_labels = labels;
    m_income = income;
    m_expense = expense;
    update();
}

void BarChart::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF plot = rect().adjusted(46, 14, -12, -30);
    if (plot.width() < 40 || plot.height() < 40)
        return;

    double maxValue = 0.0;
    for (double value : m_income) maxValue = qMax(maxValue, value);
    for (double value : m_expense) maxValue = qMax(maxValue, value);
    if (maxValue <= 0.0) maxValue = 100.0;
    const double axisMax = maxValue * 1.18;

    // 横向网格与刻度
    QFont labelFont = font();
    labelFont.setPixelSize(10);
    painter.setFont(labelFont);

    for (int i = 0; i <= 4; ++i) {
        const double y = plot.bottom() - plot.height() * i / 4.0;
        painter.setPen(QPen(Theme::grid(), 1, Qt::DashLine));
        painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        painter.setPen(Theme::muted());
        painter.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(qRound(axisMax * i / 4.0)));
    }

    const int count = qMin(m_labels.size(), qMin(m_income.size(), m_expense.size()));
    if (count <= 0)
        return;

    const double groupWidth = plot.width() / count;
    const double barWidth = qMin(22.0, groupWidth * 0.28);
    const double gap = qMin(6.0, groupWidth * 0.06);

    for (int i = 0; i < count; ++i) {
        const double centerX = plot.left() + groupWidth * (i + 0.5);
        const double incomeH = plot.height() * m_income.at(i) / axisMax;
        const double expenseH = plot.height() * m_expense.at(i) / axisMax;

        const QRectF incomeRect(centerX - barWidth - gap / 2, plot.bottom() - incomeH,
                                barWidth, incomeH);
        const QRectF expenseRect(centerX + gap / 2, plot.bottom() - expenseH,
                                 barWidth, expenseH);

        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::green());
        painter.drawRoundedRect(incomeRect, 4, 4);
        painter.setBrush(Theme::red());
        painter.drawRoundedRect(expenseRect, 4, 4);

        painter.setPen(Theme::muted());
        painter.drawText(QRectF(centerX - groupWidth / 2, plot.bottom() + 6,
                                groupWidth, 18), Qt::AlignCenter, m_labels.at(i));
    }
}

// ----------------------------- MiniCalendar --------------------------------

MiniCalendar::MiniCalendar(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(170);
}

void MiniCalendar::setMonth(int year, int month, const QMap<int, double> &dailyExpense)
{
    m_year = year;
    m_month = month;
    m_daily = dailyExpense;
    update();
}

void MiniCalendar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QStringList weekdays = {QStringLiteral("一"), QStringLiteral("二"), QStringLiteral("三"),
                                  QStringLiteral("四"), QStringLiteral("五"), QStringLiteral("六"),
                                  QStringLiteral("日")};
    const int top = 26;
    const int usable = height() - top - 6;
    const double cellW = width() / 7.0;
    const double cellH = usable / 6.0;

    QFont small = font();
    small.setPixelSize(10);
    painter.setFont(small);

    for (int i = 0; i < 7; ++i) {
        painter.setPen(Theme::muted());
        painter.drawText(QRectF(i * cellW, 2, cellW, 18), Qt::AlignCenter, weekdays.at(i));
    }

    const QDate first(m_year, m_month, 1);
    const int leading = (first.dayOfWeek() + 6) % 7; // 周一为第一列
    const int days = first.daysInMonth();
    const QDate today = QDate::currentDate();

    for (int day = 1; day <= days; ++day) {
        const int index = leading + day - 1;
        const int row = index / 7;
        if (row >= 6)
            break;
        const QRectF cell(index % 7 * cellW, top + row * cellH, cellW, cellH);
        const bool isToday = today.year() == m_year && today.month() == m_month && today.day() == day;
        const bool hasBill = m_daily.contains(day);

        if (isToday) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(Theme::green());
            painter.drawRoundedRect(cell.adjusted(3, 2, -3, -2), 8, 8);
        }

        painter.setPen(isToday ? QColor(0xFF, 0xFF, 0xFF) : Theme::text());
        painter.drawText(cell, Qt::AlignCenter, QString::number(day));

        if (hasBill && !isToday) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(Theme::red());
            painter.drawEllipse(QPointF(cell.center().x(), cell.bottom() - 5), 2.0, 2.0);
        }
    }
}
