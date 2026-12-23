#include "ui/desktop/DesktopAddPage.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QDateEdit>
#include <QDoubleValidator>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ui/Widgets.h"

DesktopAddPage::DesktopAddPage(QWidget *parent) : QWidget(parent)
{
    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(20);

    auto *title = createLabel(QStringLiteral("记一笔"), nullptr, content);
    title->setProperty("pageTitle", true);
    layout->addWidget(title);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(20);

    // ---------- 表单卡片 ----------
    auto *formCard = new CardWidget(content);
    auto *form = formCard->contentLayout();
    form->setContentsMargins(24, 22, 24, 22);
    form->setSpacing(18);

    auto *segmentBar = new QFrame(formCard);
    segmentBar->setObjectName(QStringLiteral("segmentBar"));
    segmentBar->setAttribute(Qt::WA_StyledBackground, true);
    segmentBar->setFixedHeight(42);
    auto *segmentLayout = new QHBoxLayout(segmentBar);
    segmentLayout->setContentsMargins(4, 4, 4, 4);
    segmentLayout->setSpacing(4);

    m_typeGroup = new QButtonGroup(this);
    m_typeGroup->setExclusive(true);
    auto *expenseButton = new QPushButton(QStringLiteral("支出"), segmentBar);
    auto *incomeButton = new QPushButton(QStringLiteral("收入"), segmentBar);
    for (QPushButton *button : {expenseButton, incomeButton}) {
        button->setProperty("segment", true);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
    }
    m_typeGroup->addButton(expenseButton, static_cast<int>(BillType::Expense));
    m_typeGroup->addButton(incomeButton, static_cast<int>(BillType::Income));
    segmentLayout->addWidget(expenseButton);
    segmentLayout->addWidget(incomeButton);
    form->addWidget(segmentBar);

    connect(m_typeGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_type = static_cast<BillType>(id);
        rebuildCategoryButtons();
        m_errorLabel->hide();
    });

    // 金额
    auto *amountBox = new QFrame(formCard);
    auto *amountLayout = new QHBoxLayout(amountBox);
    amountLayout->setContentsMargins(0, 0, 0, 0);
    amountLayout->setSpacing(8);
    auto *currency = createLabel(QStringLiteral("¥"), "secondary", amountBox);
    QFont currencyFont = currency->font();
    currencyFont.setPixelSize(24);
    currency->setFont(currencyFont);
    m_amountEdit = new QLineEdit(amountBox);
    m_amountEdit->setObjectName(QStringLiteral("amountInput"));
    m_amountEdit->setPlaceholderText(QStringLiteral("0.00"));
    m_amountEdit->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_amountEdit->setMinimumHeight(60);
    auto *validator = new QDoubleValidator(0.0, 99999999.0, 2, m_amountEdit);
    validator->setNotation(QDoubleValidator::StandardNotation);
    validator->setLocale(QLocale::c());
    m_amountEdit->setValidator(validator);
    amountLayout->addWidget(currency);
    amountLayout->addWidget(m_amountEdit, 1);
    form->addWidget(amountBox);

    // 分类
    form->addWidget(createSectionTitle(QStringLiteral("选择分类"), formCard));
    m_categoryLayout = new QGridLayout;
    m_categoryLayout->setHorizontalSpacing(10);
    m_categoryLayout->setVerticalSpacing(10);
    for (int column = 0; column < 5; ++column)
        m_categoryLayout->setColumnStretch(column, 1);
    form->addLayout(m_categoryLayout);
    m_categoryGroup = new QButtonGroup(this);
    m_categoryGroup->setExclusive(true);

    // 日期 / 备注
    auto *detailGrid = new QGridLayout;
    detailGrid->setHorizontalSpacing(14);
    detailGrid->setVerticalSpacing(12);
    detailGrid->addWidget(createLabel(QStringLiteral("日期"), "secondary", formCard), 0, 0);
    m_dateEdit = new QDateEdit(QDate::currentDate(), formCard);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dateEdit->setMaximumDate(QDate::currentDate());
    detailGrid->addWidget(m_dateEdit, 0, 1);
    detailGrid->addWidget(createLabel(QStringLiteral("备注"), "secondary", formCard), 1, 0);
    m_noteEdit = new QLineEdit(formCard);
    m_noteEdit->setPlaceholderText(QStringLiteral("这笔钱花在哪里了？（可选）"));
    m_noteEdit->setMaxLength(100);
    detailGrid->addWidget(m_noteEdit, 1, 1);
    form->addLayout(detailGrid);

    m_errorLabel = createLabel(QString(), "error", formCard);
    m_errorLabel->hide();
    form->addWidget(m_errorLabel);

    auto *saveButton = new QPushButton(QStringLiteral("保存账单"), formCard);
    saveButton->setProperty("variant", "primary");
    saveButton->setCursor(Qt::PointingHandCursor);
    saveButton->setMinimumHeight(46);
    connect(saveButton, &QPushButton::clicked, this, &DesktopAddPage::save);
    form->addWidget(saveButton);
    form->addStretch();

    columns->addWidget(formCard, 3);

    // ---------- 右侧提示卡 ----------
    auto *tipCard = new CardWidget(content);
    auto *tipLayout = tipCard->contentLayout();
    tipLayout->setContentsMargins(22, 22, 22, 22);
    tipLayout->addWidget(createSectionTitle(QStringLiteral("记账小贴士"), tipCard));
    const QStringList tips = {
        QStringLiteral("• 金额保留两位小数，收支方向由上方切换决定"),
        QStringLiteral("• 分类会同步到统计页的消费排行"),
        QStringLiteral("• 日期默认今天，可补记以前的账单"),
        QStringLiteral("• 保存后首页概览与统计图会立即刷新")
    };
    for (const QString &tip : tips) {
        auto *label = createLabel(tip, "secondary", tipCard);
        label->setWordWrap(true);
        tipLayout->addWidget(label);
    }
    tipLayout->addStretch();
    columns->addWidget(tipCard, 1);
    layout->addLayout(columns, 1);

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

    resetForm();
}

void DesktopAddPage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
    rebuildCategoryButtons();
}

void DesktopAddPage::resetForm()
{
    if (m_typeGroup)
        m_typeGroup->button(static_cast<int>(BillType::Expense))->setChecked(true);
    m_type = BillType::Expense;
    rebuildCategoryButtons();
    if (m_amountEdit) m_amountEdit->clear();
    if (m_noteEdit) m_noteEdit->clear();
    if (m_dateEdit) m_dateEdit->setDate(QDate::currentDate());
    if (m_errorLabel) m_errorLabel->hide();
}

void DesktopAddPage::rebuildCategoryButtons()
{
    if (!m_categoryGroup || !m_categoryLayout)
        return;

    for (QPushButton *button : m_categoryButtons) {
        m_categoryGroup->removeButton(button);
        delete button;
    }
    m_categoryButtons.clear();

    int row = 0;
    int column = 0;
    for (const Category &category : m_categories) {
        if (category.type != m_type)
            continue;
        auto *button = new QPushButton(category.name, this);
        button->setProperty("chip", true);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        m_categoryGroup->addButton(button, category.id);
        m_categoryLayout->addWidget(button, row, column);
        m_categoryButtons.append(button);
        if (++column == 5) {
            column = 0;
            ++row;
        }
    }
}

void DesktopAddPage::save()
{
    m_errorLabel->hide();
    bool ok = false;
    const double amount = m_amountEdit->text().toDouble(&ok);
    if (!ok || amount <= 0.0) {
        showError(QStringLiteral("请输入大于 0 的金额"));
        m_amountEdit->setFocus();
        return;
    }
    if (m_categoryGroup->checkedId() <= 0) {
        showError(QStringLiteral("请选择一个分类"));
        return;
    }

    Bill bill;
    bill.amount = amount;
    bill.type = m_type;
    bill.categoryId = m_categoryGroup->checkedId();
    bill.date = m_dateEdit->date();
    bill.note = m_noteEdit->text().trimmed();
    emit billSaved(bill);
}

void DesktopAddPage::showError(const QString &message)
{
    m_errorLabel->setText(message);
    m_errorLabel->show();
}
