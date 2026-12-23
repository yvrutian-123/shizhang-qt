#include "ui/NavBar.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPainter>
#include <QPixmap>
#include <QToolButton>

namespace {

// 把 SVG 图标重新着色，统一选中 / 未选中两种状态
QIcon coloredIcon(const QString &path, const QColor &color)
{
    QPixmap source(path);
    if (source.isNull())
        return QIcon();

    // 以 2 倍尺寸绘制，避免高分屏模糊
    const QPixmap scaled = source.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QPixmap tinted(scaled.size());
    tinted.fill(Qt::transparent);

    QPainter painter(&tinted);
    painter.drawPixmap(0, 0, scaled);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(tinted.rect(), color);
    painter.end();

    tinted.setDevicePixelRatio(2.0);
    return QIcon(tinted);
}

} // namespace

NavBar::NavBar(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("navBar"));
    setFixedHeight(62);

    const QStringList texts = {QStringLiteral("首页"), QStringLiteral("记账"),
                               QStringLiteral("账单"), QStringLiteral("统计"),
                               QStringLiteral("我的")};
    const QStringList icons = {QStringLiteral(":/icons/nav_home.svg"),
                               QStringLiteral(":/icons/nav_add.svg"),
                               QStringLiteral(":/icons/nav_bill.svg"),
                               QStringLiteral(":/icons/nav_stats.svg"),
                               QStringLiteral(":/icons/nav_me.svg")};

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->setSpacing(0);

    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);

    for (int i = 0; i < texts.size(); ++i) {
        auto *button = new QToolButton(this);
        button->setText(texts.at(i));
        button->setCheckable(true);
        button->setAutoRaise(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setIconSize(QSize(22, 22));
        button->setProperty("nav", true);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        m_group->addButton(button, i);
        layout->addWidget(button, 1);
        m_buttons.append(button);

        m_normalIcons.append(coloredIcon(icons.at(i), QColor(0x92, 0x9D, 0x96)));
        m_activeIcons.append(coloredIcon(icons.at(i), QColor(0x79, 0xBF, 0xA3)));
    }

    connect(m_group, &QButtonGroup::idClicked, this, [this](int id) {
        updateIcons();
        emit currentChanged(id);
    });

    setCurrentIndex(0);
}

void NavBar::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_buttons.size())
        return;

    m_buttons.at(index)->setChecked(true);
    updateIcons();
}

int NavBar::currentIndex() const
{
    return m_group->checkedId();
}

void NavBar::updateIcons()
{
    for (int i = 0; i < m_buttons.size(); ++i) {
        QToolButton *button = m_buttons.at(i);
        button->setIcon(button->isChecked() ? m_activeIcons.at(i) : m_normalIcons.at(i));
    }
}
