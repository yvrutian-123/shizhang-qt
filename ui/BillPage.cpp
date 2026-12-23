#include "ui/BillPage.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <utility>

#include "ui/Widgets.h"

BillPage::BillPage(QWidget *parent)
    : QWidget(parent)
{
    m_month = QDate(QDate::currentDate().year(), QDate::currentDate().month(), 1);
    buildUi();
}

void BillPage::buildUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 18, 16, 14);
    layout->setSpacing(10);

    // ---------- 标题 ----------
    auto *titleRow = new QHBoxLayout;
    auto *title = createLabel(QStringLiteral("账单"), nullptr, this);
    title->setProperty("pageTitle", true);
    titleRow->addWidget(title);
    titleRow->addStretch();

    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    refreshButton->setProperty("variant", "ghost");
    refreshButton->setCursor(Qt::PointingHandCursor);
    connect(refreshButton, &QPushButton::clicked, this, &BillPage::refreshRequested);
    titleRow->addWidget(refreshButton);
    layout->addLayout(titleRow);

    // ---------- 月份选择 ----------
    auto *monthRow = new QHBoxLayout;
    monthRow->setSpacing(8);
    auto *prevButton = new QPushButton(QStringLiteral("‹"), this);
    prevButton->setProperty("variant", "month");
    prevButton->setCursor(Qt::PointingHandCursor);
    auto *nextButton = new QPushButton(QStringLiteral("›"), this);
    nextButton->setProperty("variant", "month");
    nextButton->setCursor(Qt::PointingHandCursor);
    m_monthLabel = createLabel(QString(), "section", this);
    m_monthLabel->setAlignment(Qt::AlignCenter);

    monthRow->addWidget(prevButton);
    monthRow->addStretch();
    monthRow->addWidget(m_monthLabel);
    monthRow->addStretch();
    monthRow->addWidget(nextButton);
    layout->addLayout(monthRow);

    connect(prevButton, &QPushButton::clicked, this, [this] { shiftMonth(-1); });
    connect(nextButton, &QPushButton::clicked, this, [this] { shiftMonth(1); });

    // ---------- 收支筛选 ----------
    auto *segmentBar = new QFrame(this);
    segmentBar->setObjectName(QStringLiteral("segmentBar"));
    segmentBar->setAttribute(Qt::WA_StyledBackground, true);
    segmentBar->setFixedHeight(38);
    auto *segmentLayout = new QHBoxLayout(segmentBar);
    segmentLayout->setContentsMargins(4, 4, 4, 4);
    segmentLayout->setSpacing(4);

    m_typeGroup = new QButtonGroup(this);
    m_typeGroup->setExclusive(true);
    const QStringList typeTexts = {QStringLiteral("全部"), QStringLiteral("支出"),
                                   QStringLiteral("收入")};
    for (int i = 0; i < typeTexts.size(); ++i) {
        auto *button = new QPushButton(typeTexts.at(i), segmentBar);
        button->setProperty("segment", true);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        m_typeGroup->addButton(button, i);
        segmentLayout->addWidget(button);
    }
    m_typeGroup->button(0)->setChecked(true);
    layout->addWidget(segmentBar);

    connect(m_typeGroup, &QButtonGroup::idClicked, this, [this](int) { emit filtersChanged(); });

    // ---------- 分类筛选 ----------
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem(QStringLiteral("全部分类"), -1);
    layout->addWidget(m_categoryCombo);
    connect(m_categoryCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        emit filtersChanged();
    });

    // ---------- 关键词搜索 ----------
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索备注或分类"));
    m_searchEdit->setClearButtonEnabled(true);
    layout->addWidget(m_searchEdit);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString &) {
        emit filtersChanged();
    });

    // ---------- 统计摘要 ----------
    m_summaryLabel = createLabel(QString(), "secondary", this);
    layout->addWidget(m_summaryLabel);

    // ---------- 账单列表 ----------
    auto *listContent = new QWidget(this);
    m_listLayout = new QVBoxLayout(listContent);
    m_listLayout->setContentsMargins(0, 0, 4, 0);
    m_listLayout->setSpacing(2);

    auto *listScroll = new QScrollArea(this);
    listScroll->setWidgetResizable(true);
    listScroll->setWidget(listContent);
    listScroll->setFrameShape(QFrame::NoFrame);
    listScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    listScroll->viewport()->setAutoFillBackground(false);
    layout->addWidget(listScroll, 1);

    updateMonthLabel();
    m_summaryLabel->setText(QStringLiteral("暂无账单"));
}

void BillPage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;

    const QSignalBlocker blocker(m_categoryCombo);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(QStringLiteral("全部分类"), -1);

    for (const Category &category : std::as_const(m_categories)) {
        if (category.type != BillType::Expense)
            continue;
        m_categoryCombo->addItem(category.name, category.id);
    }
    m_categoryCombo->insertSeparator(m_categoryCombo->count());
    for (const Category &category : std::as_const(m_categories)) {
        if (category.type != BillType::Income)
            continue;
        m_categoryCombo->addItem(category.name, category.id);
    }
}

void BillPage::setBills(const QList<Bill> &bills)
{
    m_bills = bills;
    rebuildList();
}

QString BillPage::currentMonth() const
{
    return monthKey(m_month);
}

int BillPage::currentTypeFilter() const
{
    return m_typeGroup->checkedId() - 1; // 0 全部 -> -1，1 支出 -> 0，2 收入 -> 1
}

int BillPage::currentCategoryFilter() const
{
    return m_categoryCombo->currentData().toInt();
}

QString BillPage::currentKeyword() const
{
    return m_searchEdit->text();
}

void BillPage::shiftMonth(int delta)
{
    m_month = m_month.addMonths(delta);
    updateMonthLabel();
    emit filtersChanged();
}

void BillPage::updateMonthLabel()
{
    m_monthLabel->setText(QStringLiteral("%1年%2月").arg(m_month.year()).arg(m_month.month()));
}

void BillPage::rebuildList()
{
    while (QLayoutItem *item = m_listLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    if (m_bills.isEmpty()) {
        m_listLayout->addWidget(
            createLabel(QStringLiteral("没有符合条件的账单"), "empty", this));
        m_summaryLabel->setText(QStringLiteral("暂无账单"));
        m_listLayout->addStretch();
        return;
    }

    double income = 0.0;
    double expense = 0.0;
    for (const Bill &bill : std::as_const(m_bills)) {
        if (bill.type == BillType::Income)
            income += bill.amount;
        else
            expense += bill.amount;

        auto *row = new BillRow(bill, categoryById(m_categories, bill.categoryId), true, this);
        row->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(row, &BillRow::clicked, this, &BillPage::billDetailRequested);
        connect(row, &QWidget::customContextMenuRequested, this,
                [this, row](const QPoint &pos) { showRowMenu(row, row->mapToGlobal(pos)); });
        m_listLayout->addWidget(row);
    }

    m_summaryLabel->setText(QStringLiteral("共 %1 笔 · 支出 ¥%2 · 收入 ¥%3")
                                .arg(m_bills.size())
                                .arg(formatAmount(expense), formatAmount(income)));
    m_listLayout->addStretch();
}

void BillPage::showRowMenu(BillRow *row, const QPoint &globalPos)
{
    if (!row)
        return;

    const int billId = row->billId();
    QMenu menu(this);
    QAction *detailAction = menu.addAction(QStringLiteral("查看详情"));
    QAction *editAction = menu.addAction(QStringLiteral("修改账单"));
    QAction *deleteAction = menu.addAction(QStringLiteral("删除账单"));

    const QAction *selected = menu.exec(globalPos);
    if (selected == detailAction)
        emit billDetailRequested(billId);
    else if (selected == editAction)
        emit billEditRequested(billId);
    else if (selected == deleteAction)
        emit billDeleteRequested(billId);
}

