#include "ui/desktop/DesktopSettingsPage.h"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ui/Widgets.h"
#include "ui/desktop/Theme.h"

DesktopSettingsPage::DesktopSettingsPage(QWidget *parent) : QWidget(parent)
{
    buildUi();
}

void DesktopSettingsPage::buildUi()
{
    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(18);

    auto *title = createLabel(QStringLiteral("我的"), nullptr, content);
    title->setProperty("pageTitle", true);
    layout->addWidget(title);

    auto *columns = new QHBoxLayout;
    columns->setSpacing(18);
    auto *left = new QVBoxLayout;
    left->setSpacing(18);
    auto *right = new QVBoxLayout;
    right->setSpacing(18);

    // ---------- 预算卡 ----------
    auto *budgetCard = new CardWidget(content);
    budgetCard->contentLayout()->setContentsMargins(22, 20, 22, 20);
    budgetCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("本月预算"), budgetCard));
    m_budgetValueLabel = createLabel(QStringLiteral("当前：¥ 0.00"), "secondary", budgetCard);
    budgetCard->contentLayout()->addWidget(m_budgetValueLabel);

    auto *budgetRow = new QHBoxLayout;
    budgetRow->setSpacing(12);
    m_budgetSpin = new QDoubleSpinBox(budgetCard);
    m_budgetSpin->setRange(0.0, 999999.0);
    m_budgetSpin->setDecimals(2);
    m_budgetSpin->setPrefix(QStringLiteral("¥ "));
    m_budgetSpin->setMinimumHeight(40);
    budgetRow->addWidget(m_budgetSpin, 1);

    auto *saveButton = new QPushButton(QStringLiteral("保存预算"), budgetCard);
    saveButton->setProperty("variant", "primary");
    saveButton->setCursor(Qt::PointingHandCursor);
    saveButton->setMinimumHeight(40);
    connect(saveButton, &QPushButton::clicked, this, [this] {
        emit budgetChanged(m_budgetSpin->value());
    });
    budgetRow->addWidget(saveButton);
    budgetCard->contentLayout()->addLayout(budgetRow);
    left->addWidget(budgetCard);

    // ---------- 外观 ----------
    auto *appearanceCard = new CardWidget(content);
    appearanceCard->contentLayout()->setContentsMargins(22, 20, 22, 20);
    appearanceCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("外观设置"), appearanceCard));
    auto *darkRow = new QHBoxLayout;
    darkRow->addWidget(createLabel(QStringLiteral("深色模式"), nullptr, appearanceCard));
    darkRow->addStretch();
    m_darkSwitch = new QCheckBox(appearanceCard);
    m_darkSwitch->setCursor(Qt::PointingHandCursor);
    connect(m_darkSwitch, &QCheckBox::toggled, this, &DesktopSettingsPage::darkModeToggled);
    darkRow->addWidget(m_darkSwitch);
    appearanceCard->contentLayout()->addLayout(darkRow);
    auto *hint = createLabel(QStringLiteral("切换后图表、卡片与表格会同步换肤"), "secondary", appearanceCard);
    appearanceCard->contentLayout()->addWidget(hint);
    left->addWidget(appearanceCard);

    // ---------- 软件介绍 ----------
    auto *aboutCard = new CardWidget(content);
    aboutCard->contentLayout()->setContentsMargins(22, 20, 22, 20);
    aboutCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("关于拾账"), aboutCard));
    const QStringList lines = {
        QStringLiteral("拾账 · 记账管理软件（Qt 桌面版）"),
        QStringLiteral("版本 1.0 · 基于 Qt 6 / C++ / SQLite"),
        QStringLiteral("功能：概览、记账、账单筛选、统计图表、预算管理")
    };
    for (const QString &line : lines) {
        auto *label = createLabel(line, "secondary", aboutCard);
        label->setWordWrap(true);
        aboutCard->contentLayout()->addWidget(label);
    }
    left->addWidget(aboutCard);

    // ---------- 分类总览 ----------
    auto *categoryCard = new CardWidget(content);
    categoryCard->contentLayout()->setContentsMargins(22, 20, 22, 20);
    categoryCard->contentLayout()->addWidget(createSectionTitle(QStringLiteral("分类总览"), categoryCard));
    categoryCard->contentLayout()->addWidget(createLabel(QStringLiteral("支出分类"), "secondary", categoryCard));
    m_expenseChips = new QVBoxLayout;
    m_expenseChips->setSpacing(6);
    categoryCard->contentLayout()->addLayout(m_expenseChips);
    categoryCard->contentLayout()->addWidget(createLabel(QStringLiteral("收入分类"), "secondary", categoryCard));
    m_incomeChips = new QVBoxLayout;
    m_incomeChips->setSpacing(6);
    categoryCard->contentLayout()->addLayout(m_incomeChips);
    right->addWidget(categoryCard);

    columns->addLayout(left, 1);
    columns->addLayout(right, 1);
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
}

void DesktopSettingsPage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
    rebuildCategoryChips();
}

void DesktopSettingsPage::rebuildCategoryChips()
{
    for (QVBoxLayout *layout : {m_expenseChips, m_incomeChips}) {
        while (QLayoutItem *item = layout->takeAt(0)) {
            delete item->widget();
            delete item;
        }
    }

    for (const Category &category : m_categories) {
        auto *row = new QFrame(this);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);
        auto *badge = new QLabel(category.icon.isEmpty() ? category.name.left(1) : category.icon.left(1), row);
        badge->setFixedSize(28, 28);
        badge->setAlignment(Qt::AlignCenter);
        badge->setStyleSheet(QStringLiteral("background:#E6F3EC;color:#3D8A6D;border-radius:14px;font-weight:700;"));
        rowLayout->addWidget(badge);
        rowLayout->addWidget(createLabel(category.name, nullptr, row));
        rowLayout->addStretch();
        rowLayout->addWidget(createLabel(billTypeText(category.type), "secondary", row));
        (category.type == BillType::Expense ? m_expenseChips : m_incomeChips)->addWidget(row);
    }
}

void DesktopSettingsPage::setBudgetAmount(double amount)
{
    m_budgetValueLabel->setText(QStringLiteral("当前：¥ %1").arg(Theme::money(amount)));
    m_budgetSpin->setValue(amount);
}

void DesktopSettingsPage::setDarkMode(bool enabled)
{
    if (m_darkSwitch->isChecked() != enabled)
        m_darkSwitch->setChecked(enabled);
}
