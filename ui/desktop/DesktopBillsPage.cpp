#include "ui/desktop/DesktopBillsPage.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "ui/Widgets.h"
#include "ui/desktop/Theme.h"

DesktopBillsPage::DesktopBillsPage(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    auto *header = new QHBoxLayout;
    auto *title = createLabel(QStringLiteral("账单明细"), nullptr, this);
    title->setProperty("pageTitle", true);
    m_summaryLabel = createLabel(QString(), "secondary", this);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_summaryLabel);
    layout->addLayout(header);

    // ---------- 筛选栏 ----------
    auto *filterCard = new CardWidget(this);
    auto *filterLayout = new QHBoxLayout;
    filterLayout->setContentsMargins(16, 14, 16, 14);
    filterLayout->setSpacing(12);

    auto *prev = new QPushButton(QStringLiteral("‹"), filterCard);
    auto *next = new QPushButton(QStringLiteral("›"), filterCard);
    for (QPushButton *button : {prev, next}) {
        button->setProperty("variant", "month");
        button->setCursor(Qt::PointingHandCursor);
    }
    m_monthLabel = createLabel(QString(), "section", filterCard);
    m_monthLabel->setMinimumWidth(96);
    m_monthLabel->setAlignment(Qt::AlignCenter);

    m_typeCombo = new QComboBox(filterCard);
    m_typeCombo->addItem(QStringLiteral("全部收支"), -1);
    m_typeCombo->addItem(QStringLiteral("支出"), 0);
    m_typeCombo->addItem(QStringLiteral("收入"), 1);

    m_categoryCombo = new QComboBox(filterCard);
    m_categoryCombo->addItem(QStringLiteral("全部分类"), -1);

    m_searchEdit = new QLineEdit(filterCard);
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索备注或分类…"));
    m_searchEdit->setMinimumWidth(180);

    auto *refresh = new QPushButton(QStringLiteral("刷新"), filterCard);
    refresh->setProperty("variant", "secondary");
    refresh->setCursor(Qt::PointingHandCursor);

    filterLayout->addWidget(prev);
    filterLayout->addWidget(m_monthLabel);
    filterLayout->addWidget(next);
    filterLayout->addSpacing(12);
    filterLayout->addWidget(m_typeCombo);
    filterLayout->addWidget(m_categoryCombo);
    filterLayout->addWidget(m_searchEdit, 1);
    filterLayout->addWidget(refresh);
    filterCard->contentLayout()->addLayout(filterLayout);
    layout->addWidget(filterCard);

    connect(prev, &QPushButton::clicked, this, [this] { shiftMonth(-1); });
    connect(next, &QPushButton::clicked, this, [this] { shiftMonth(1); });
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &DesktopBillsPage::filtersChanged);
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &DesktopBillsPage::filtersChanged);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &DesktopBillsPage::filtersChanged);
    connect(refresh, &QPushButton::clicked, this, &DesktopBillsPage::filtersChanged);

    // ---------- 表格 ----------
    auto *tableCard = new CardWidget(this);
    auto *tableCardLayout = new QVBoxLayout;
    tableCardLayout->setContentsMargins(0, 0, 0, 0);

    m_table = new QTableWidget(0, 7, tableCard);
    m_table->setHorizontalHeaderLabels({QStringLiteral("日期"), QStringLiteral("分类"),
                                        QStringLiteral("类型"), QStringLiteral("备注"),
                                        QStringLiteral("金额"), QStringLiteral("操作"),
                                        QStringLiteral("")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->verticalHeader()->setDefaultSectionSize(56);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(false);
    m_table->setShowGrid(false);
    tableCardLayout->addWidget(m_table, 1);
    tableCard->contentLayout()->addLayout(tableCardLayout);
    layout->addWidget(tableCard, 1);

    updateMonthLabel();
}

void DesktopBillsPage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
    refillCategoryCombo();
}

void DesktopBillsPage::refillCategoryCombo()
{
    const int previous = m_categoryCombo->currentData().toInt();
    m_categoryCombo->blockSignals(true);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(QStringLiteral("全部分类"), -1);
    for (const Category &category : m_categories) {
        const QString label = QStringLiteral("%1 · %2").arg(
            billTypeText(category.type), category.name);
        m_categoryCombo->addItem(label, category.id);
    }
    const int index = m_categoryCombo->findData(previous);
    m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);
    m_categoryCombo->blockSignals(false);
}

void DesktopBillsPage::setBills(const QList<Bill> &bills)
{
    m_bills = bills;
    m_table->setRowCount(bills.size());

    double income = 0.0;
    double expense = 0.0;
    for (const Bill &bill : bills) {
        if (bill.type == BillType::Income) income += bill.amount;
        else expense += bill.amount;
    }
    m_summaryLabel->setText(QStringLiteral("共 %1 笔 · 收入 ¥%2 · 支出 ¥%3")
                                .arg(bills.size()).arg(Theme::money(income))
                                .arg(Theme::money(expense)));

    for (int row = 0; row < bills.size(); ++row) {
        const Bill &bill = bills.at(row);
        const Category category = categoryById(m_categories, bill.categoryId);

        auto *dateItem = new QTableWidgetItem(bill.date.toString(QStringLiteral("yyyy-MM-dd")));
        auto *categoryItem = new QTableWidgetItem(category.name);
        auto *typeItem = new QTableWidgetItem(billTypeText(bill.type));
        auto *noteItem = new QTableWidgetItem(bill.note.isEmpty() ? QStringLiteral("—") : bill.note);
        auto *amountItem = new QTableWidgetItem(
            QStringLiteral("%1 ¥%2").arg(bill.type == BillType::Income ? QStringLiteral("+")
                                                                       : QStringLiteral("-"))
                .arg(Theme::money(bill.amount)));
        amountItem->setForeground(bill.type == BillType::Income ? Theme::green() : Theme::red());

        m_table->setItem(row, 0, dateItem);
        m_table->setItem(row, 1, categoryItem);
        m_table->setItem(row, 2, typeItem);
        m_table->setItem(row, 3, noteItem);
        m_table->setItem(row, 4, amountItem);

        auto *actions = new QWidget(m_table);
        actions->setAttribute(Qt::WA_StyledBackground, true);
        actions->setStyleSheet(QStringLiteral("background:transparent;"));
        auto *actionLayout = new QHBoxLayout(actions);
        actionLayout->setContentsMargins(4, 6, 4, 6);
        actionLayout->setSpacing(6);

        auto *detail = new QPushButton(QStringLiteral("详"), actions);
        auto *edit = new QPushButton(QStringLiteral("改"), actions);
        auto *remove = new QPushButton(QStringLiteral("删"), actions);
        detail->setToolTip(QStringLiteral("查看详情"));
        edit->setToolTip(QStringLiteral("编辑账单"));
        remove->setToolTip(QStringLiteral("删除账单"));
        for (QPushButton *button : {detail, edit, remove}) {
            button->setStyleSheet(QStringLiteral(
                "QPushButton{background:#3D8A6D;color:#FFFFFF;border:none;border-radius:6px;"
                "font-size:13px;}"
                "QPushButton:hover{background:#2F7459;}"));
            button->setFixedSize(34, 30);
        }
        const int id = bill.id;
        connect(detail, &QPushButton::clicked, this, [this, id] { emit billDetailRequested(id); });
        connect(edit, &QPushButton::clicked, this, [this, id] { emit billEditRequested(id); });
        connect(remove, &QPushButton::clicked, this, [this, id] { emit billDeleteRequested(id); });
        actionLayout->addWidget(detail);
        actionLayout->addWidget(edit);
        actionLayout->addWidget(remove);
        m_table->setCellWidget(row, 5, actions);

        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(id)));
        m_table->item(row, 6)->setFlags(Qt::NoItemFlags);
        m_table->hideColumn(6);
    }
}

QString DesktopBillsPage::currentMonth() const { return monthKey(m_month); }

int DesktopBillsPage::currentTypeFilter() const { return m_typeCombo->currentData().toInt(); }

int DesktopBillsPage::currentCategoryFilter() const { return m_categoryCombo->currentData().toInt(); }

QString DesktopBillsPage::currentKeyword() const { return m_searchEdit->text().trimmed(); }

void DesktopBillsPage::shiftMonth(int delta)
{
    m_month = m_month.addMonths(delta);
    updateMonthLabel();
    emit filtersChanged();
}

void DesktopBillsPage::updateMonthLabel()
{
    m_monthLabel->setText(QStringLiteral("%1年%2月").arg(m_month.year()).arg(m_month.month()));
}
