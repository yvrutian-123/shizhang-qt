#pragma once

#include <QDate>
#include <QList>
#include <QPoint>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"

class BillRow;
class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;

// 账单页：月份 / 收支 / 分类 / 关键词筛选 + 账单列表
// 页面本身不保存业务数据，筛选条件变化时发出 filtersChanged()，
// 由 MainWindow 调用 BillService 查询后再通过 setBills() 回填。
class BillPage : public QWidget
{
    Q_OBJECT
public:
    explicit BillPage(QWidget *parent = nullptr);

    void setCategories(const QList<Category> &categories);
    void setBills(const QList<Bill> &bills);

    QString currentMonth() const;        // yyyy-MM
    int currentTypeFilter() const;       // -1 全部 / 0 支出 / 1 收入
    int currentCategoryFilter() const;   // -1 全部分类
    QString currentKeyword() const;

signals:
    void filtersChanged();
    void refreshRequested();
    void billDetailRequested(int billId);
    void billEditRequested(int billId);
    void billDeleteRequested(int billId);

private:
    void buildUi();
    void shiftMonth(int delta);
    void updateMonthLabel();
    void rebuildList();
    void showRowMenu(BillRow *row, const QPoint &globalPos);

    QList<Category> m_categories;
    QList<Bill> m_bills;
    QDate m_month = QDate::currentDate();

    QLabel *m_monthLabel = nullptr;
    QButtonGroup *m_typeGroup = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QVBoxLayout *m_listLayout = nullptr;
};
