#include "ui/SettingsPage.h"

#include <QCheckBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStringList>
#include <QVBoxLayout>

#include "ui/Widgets.h"

namespace {

// 简版开关控件：QCheckBox 只借用点击与 toggled 信号，外观全部自绘
class SwitchButton : public QCheckBox
{
public:
    explicit SwitchButton(QWidget *parent = nullptr)
        : QCheckBox(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setFixedSize(46, 26);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF track = rect().adjusted(1, 1, -1, -1);
        painter.setPen(Qt::NoPen);
        painter.setBrush(isChecked() ? QColor(0x79, 0xBF, 0xA3) : QColor(0xDD, 0xE4, 0xDE));
        painter.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

        const qreal knobDiameter = track.height() - 6.0;
        const qreal knobX = isChecked() ? track.right() - knobDiameter - 3.0 : track.left() + 3.0;
        painter.setBrush(Qt::white);
        painter.drawEllipse(QRectF(knobX, track.top() + 3.0, knobDiameter, knobDiameter));
    }
};

// 统一风格的设置条目：整行可点击
QPushButton *createSettingsRow(const QString &title, const QString &value = QString(),
                               QWidget *parent = nullptr)
{
    auto *button = new QPushButton(parent);
    button->setProperty("settingsRow", true);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(48);

    auto *layout = new QHBoxLayout(button);
    layout->setContentsMargins(14, 10, 12, 10);
    layout->setSpacing(8);

    auto *titleLabel = createLabel(title, nullptr, button);
    titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(titleLabel);
    layout->addStretch();

    if (!value.isEmpty()) {
        auto *valueLabel = createLabel(value, "secondary", button);
        valueLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
        layout->addWidget(valueLabel);
    }

    auto *chevron = createLabel(QStringLiteral("›"), "chevron", button);
    chevron->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(chevron);

    return button;
}

// 预算管理对话框
class BudgetDialog : public QDialog
{
public:
    BudgetDialog(double currentAmount, QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("预算管理"));
        setFixedWidth(300);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 20, 20, 18);
        layout->setSpacing(12);

        auto *title = new QLabel(QStringLiteral("设置本月预算"), this);
        title->setProperty("role", "section");
        layout->addWidget(title);

        auto *hint = new QLabel(QStringLiteral("预算用于首页的进度展示，可随时修改。"), this);
        hint->setProperty("role", "secondary");
        hint->setWordWrap(true);
        layout->addWidget(hint);

        m_spinBox = new QDoubleSpinBox(this);
        m_spinBox->setRange(0.0, 999999.99);
        m_spinBox->setDecimals(2);
        m_spinBox->setPrefix(QStringLiteral("¥ "));
        m_spinBox->setValue(currentAmount);
        layout->addWidget(m_spinBox);

        auto *buttonLayout = new QHBoxLayout;
        buttonLayout->setSpacing(10);
        auto *cancelButton = new QPushButton(QStringLiteral("取消"), this);
        cancelButton->setProperty("variant", "ghost");
        auto *saveButton = new QPushButton(QStringLiteral("保存"), this);
        saveButton->setProperty("variant", "primary");
        saveButton->setMinimumHeight(38);
        buttonLayout->addStretch();
        buttonLayout->addWidget(cancelButton);
        buttonLayout->addWidget(saveButton);
        layout->addLayout(buttonLayout);

        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
        connect(saveButton, &QPushButton::clicked, this, &QDialog::accept);
    }

    double amount() const { return m_spinBox->value(); }

private:
    QDoubleSpinBox *m_spinBox = nullptr;
};

// 分类管理对话框（当前为只读展示）
class CategoryDialog : public QDialog
{
public:
    CategoryDialog(const QList<Category> &categories, QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("账单分类管理"));
        setFixedWidth(320);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(20, 20, 20, 18);
        layout->setSpacing(10);

        auto *title = new QLabel(QStringLiteral("账单分类"), this);
        title->setProperty("role", "section");
        layout->addWidget(title);

        layout->addWidget(createLabel(QStringLiteral("支出分类"), "secondary", this));
        layout->addWidget(createCategoryNames(categories, BillType::Expense));

        layout->addSpacing(4);
        layout->addWidget(createLabel(QStringLiteral("收入分类"), "secondary", this));
        layout->addWidget(createCategoryNames(categories, BillType::Income));

        auto *note = createLabel(QStringLiteral("分类的新增 / 修改 / 删除将在后续版本开放。"),
                                 "secondary", this);
        note->setWordWrap(true);
        layout->addSpacing(4);
        layout->addWidget(note);

        auto *closeButton = new QPushButton(QStringLiteral("关闭"), this);
        closeButton->setProperty("variant", "primary");
        closeButton->setMinimumHeight(38);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

        auto *buttonLayout = new QHBoxLayout;
        buttonLayout->addStretch();
        buttonLayout->addWidget(closeButton);
        layout->addLayout(buttonLayout);
    }

private:
    QLabel *createCategoryNames(const QList<Category> &categories, BillType type)
    {
        QStringList names;
        for (const Category &category : categories) {
            if (category.type == type)
                names << category.name;
        }
        auto *label = createLabel(names.join(QStringLiteral("   ·   ")), nullptr, this);
        label->setWordWrap(true);
        return label;
    }
};

// 软件介绍对话框
class AboutDialog : public QDialog
{
public:
    explicit AboutDialog(QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("软件介绍"));
        setFixedWidth(300);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(22, 22, 22, 18);
        layout->setSpacing(8);

        auto *name = new QLabel(QStringLiteral("拾账"), this);
        name->setProperty("pageTitle", true);
        layout->addWidget(name);

        auto *version = createLabel(QStringLiteral("版本 0.1.0 · Qt Widgets 课程作业"), "secondary", this);
        layout->addWidget(version);
        layout->addSpacing(6);

        auto *description = createLabel(
            QStringLiteral("拾账是一款模拟手机交互的个人记账应用，"
                           "帮助你记录日常收支、查看本月概览与消费统计。\n\n"
                           "技术栈：C++17 / Qt Widgets / Qt SQL / Qt Charts / CMake。"),
            nullptr, this);
        description->setWordWrap(true);
        layout->addWidget(description);

        auto *closeButton = new QPushButton(QStringLiteral("关闭"), this);
        closeButton->setProperty("variant", "primary");
        closeButton->setMinimumHeight(38);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

        auto *buttonLayout = new QHBoxLayout;
        buttonLayout->addStretch();
        buttonLayout->addWidget(closeButton);
        layout->addLayout(buttonLayout);
    }
};

} // namespace

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void SettingsPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *content = new QWidget(this);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(16, 18, 16, 20);
    layout->setSpacing(14);

    // ---------- 个人信息 ----------
    auto *profileCard = new CardWidget(content);
    auto *profileLayout = new QHBoxLayout;
    profileLayout->setSpacing(14);

    auto *avatar = new QLabel(QStringLiteral("拾"), profileCard);
    avatar->setFixedSize(56, 56);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(
        QStringLiteral("background: #E6F3EC; color: #3D8A6D; border-radius: 28px;"
                       "font-size: 22px; font-weight: 700;"));
    profileLayout->addWidget(avatar);

    auto *infoLayout = new QVBoxLayout;
    infoLayout->setSpacing(4);
    auto *nameLabel = new QLabel(QStringLiteral("拾账用户"), profileCard);
    QFont nameFont = nameLabel->font();
    nameFont.setPixelSize(16);
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);
    infoLayout->addWidget(nameLabel);
    infoLayout->addWidget(createLabel(QStringLiteral("记录每一笔，看清每一分"), "secondary",
                                      profileCard));
    profileLayout->addLayout(infoLayout);
    profileLayout->addStretch();

    profileCard->contentLayout()->addLayout(profileLayout);
    layout->addWidget(profileCard);

    // ---------- 财务设置 ----------
    auto *financeCard = new CardWidget(content);
    auto *financeLayout = financeCard->contentLayout();
    financeLayout->setSpacing(0);

    auto *budgetRow = createSettingsRow(QStringLiteral("预算管理"), QString(), financeCard);
    m_budgetValueLabel = createLabel(QStringLiteral("¥ 0.00"), "secondary", budgetRow);
    m_budgetValueLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    // 把预算金额插到箭头前面
    auto *budgetRowLayout = qobject_cast<QHBoxLayout *>(budgetRow->layout());
    if (budgetRowLayout)
        budgetRowLayout->insertWidget(budgetRowLayout->count() - 2, m_budgetValueLabel);
    connect(budgetRow, &QPushButton::clicked, this, [this] {
        showBudgetDialog();
    });
    financeLayout->addWidget(budgetRow);
    financeLayout->addWidget(createDivider(financeCard));

    auto *categoryRow = createSettingsRow(QStringLiteral("账单分类管理"), QString(), financeCard);
    connect(categoryRow, &QPushButton::clicked, this, [this] {
        showCategoryDialog();
    });
    financeLayout->addWidget(categoryRow);
    layout->addWidget(financeCard);

    // ---------- 通用设置 ----------
    auto *generalCard = new CardWidget(content);
    auto *generalLayout = generalCard->contentLayout();
    generalLayout->setSpacing(0);

    auto *darkRow = new QWidget(generalCard);
    auto *darkLayout = new QHBoxLayout(darkRow);
    darkLayout->setContentsMargins(14, 10, 12, 10);
    darkLayout->addWidget(createLabel(QStringLiteral("深色模式"), nullptr, darkRow));
    darkLayout->addStretch();
    m_darkSwitch = new SwitchButton(darkRow);
    darkLayout->addWidget(m_darkSwitch);
    connect(m_darkSwitch, &QCheckBox::toggled, this, &SettingsPage::darkModeToggled);
    generalLayout->addWidget(darkRow);
    generalLayout->addWidget(createDivider(generalCard));

    auto *aboutRow = createSettingsRow(QStringLiteral("软件介绍"), QStringLiteral("v0.1.0"),
                                       generalCard);
    connect(aboutRow, &QPushButton::clicked, this, [this] {
        showAboutDialog();
    });
    generalLayout->addWidget(aboutRow);
    layout->addWidget(generalCard);

    auto *footer = createLabel(QStringLiteral("拾账 · Qt Widgets 课程作业"), "secondary", content);
    footer->setAlignment(Qt::AlignCenter);
    layout->addSpacing(4);
    layout->addWidget(footer);

    layout->addStretch();
    root->addWidget(createPageScroll(content, this));
}

void SettingsPage::setCategories(const QList<Category> &categories)
{
    m_categories = categories;
}

void SettingsPage::setBudgetAmount(double amount)
{
    m_budgetAmount = amount;
    if (m_budgetValueLabel)
        m_budgetValueLabel->setText(QStringLiteral("¥ %1").arg(formatAmount(amount)));
}

void SettingsPage::setDarkMode(bool enabled)
{
    if (!m_darkSwitch)
        return;
    const QSignalBlocker blocker(m_darkSwitch);
    m_darkSwitch->setChecked(enabled);
}

void SettingsPage::showBudgetDialog()
{
    BudgetDialog dialog(m_budgetAmount, this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    setBudgetAmount(dialog.amount());
    emit budgetChanged(dialog.amount());
}

void SettingsPage::showCategoryDialog()
{
    CategoryDialog dialog(m_categories, this);
    dialog.exec();
}

void SettingsPage::showAboutDialog()
{
    AboutDialog dialog(this);
    dialog.exec();
}
