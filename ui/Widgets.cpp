#include "ui/Widgets.h"

#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

namespace {

// 分类徽标配色（浅底 + 深色文字），与 main.qss 中的主题色保持一致
const char *kBadgeBackgrounds[] = {"#E6F3EC", "#FDF1EC", "#EDF1FA", "#F4F0F8"};
const char *kBadgeForegrounds[] = {"#3D8A6D", "#C97155", "#5A78B8", "#8A6BA8"};

} // namespace

// ----------------------------- CardWidget ---------------------------------

CardWidget::CardWidget(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("card"));
    setAttribute(Qt::WA_StyledBackground, true);

    m_contentLayout = new QVBoxLayout(this);
    m_contentLayout->setContentsMargins(16, 16, 16, 16);
    m_contentLayout->setSpacing(10);

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(18);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(38, 53, 47, 20));
    setGraphicsEffect(shadow);
}

// ---------------------------- CategoryBadge --------------------------------

CategoryBadge::CategoryBadge(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(40, 40);
}

void CategoryBadge::setCategory(const Category &category)
{
    m_glyph = category.icon.isEmpty() ? category.name.left(1) : category.icon.left(1);
    m_colorIndex = qAbs(category.id) % 4;
    update();
}

QSize CategoryBadge::sizeHint() const
{
    return QSize(40, 40);
}

void CategoryBadge::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF rect = this->rect().adjusted(0, 0, -1, -1);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QLatin1String(kBadgeBackgrounds[m_colorIndex])));
    painter.drawEllipse(rect);

    QFont glyphFont = font();
    glyphFont.setPixelSize(15);
    glyphFont.setBold(true);
    painter.setFont(glyphFont);
    painter.setPen(QColor(QLatin1String(kBadgeForegrounds[m_colorIndex])));
    painter.drawText(rect, Qt::AlignCenter, m_glyph);
}

// ------------------------------- BillRow -----------------------------------

BillRow::BillRow(const Bill &bill, const Category &category, bool clickable, QWidget *parent)
    : QFrame(parent)
    , m_bill(bill)
    , m_clickable(clickable)
{
    setObjectName(QStringLiteral("billRow"));
    setAttribute(Qt::WA_StyledBackground, true);
    if (m_clickable)
        setCursor(Qt::PointingHandCursor);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 8, 4, 8);
    layout->setSpacing(12);

    auto *badge = new CategoryBadge(this);
    badge->setCategory(category);
    layout->addWidget(badge, 0, Qt::AlignVCenter);

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(3);

    auto *title = createLabel(category.name, "section", this);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    const QString dateText = bill.date.toString(QStringLiteral("M月d日"));
    const QString subtitleText = bill.note.isEmpty()
                                     ? dateText
                                     : QStringLiteral("%1 · %2").arg(bill.note, dateText);
    auto *subtitle = createLabel(subtitleText, "secondary", this);
    subtitle->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    textLayout->addWidget(title);
    textLayout->addWidget(subtitle);
    layout->addLayout(textLayout, 1);

    auto *amountLayout = new QVBoxLayout;
    amountLayout->setContentsMargins(0, 0, 0, 0);
    amountLayout->setSpacing(3);

    auto *amount = createLabel(formatSignedAmount(bill),
                               bill.type == BillType::Income ? "income" : "expense", this);
    amount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto *type = createLabel(billTypeText(bill.type), "secondary", this);
    type->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    amountLayout->addWidget(amount);
    amountLayout->addWidget(type);
    layout->addLayout(amountLayout, 0);
}

void BillRow::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_clickable && event->button() == Qt::LeftButton
        && rect().contains(event->position().toPoint())) {
        emit clicked(m_bill.id);
    }
    QFrame::mouseReleaseEvent(event);
}

// ------------------------------ 工具函数 -----------------------------------

QScrollArea *createPageScroll(QWidget *content, QWidget *parent)
{
    auto *scroll = new QScrollArea(parent);
    scroll->setWidgetResizable(true);
    scroll->setWidget(content);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->viewport()->setAutoFillBackground(false);
    content->setAutoFillBackground(false);
    return scroll;
}

QLabel *createLabel(const QString &text, const char *role, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    if (role)
        label->setProperty("role", QString::fromLatin1(role));
    return label;
}

QLabel *createSectionTitle(const QString &text, QWidget *parent)
{
    return createLabel(text, "section", parent);
}

QFrame *createDivider(QWidget *parent)
{
    auto *divider = new QFrame(parent);
    divider->setProperty("divider", true);
    divider->setFixedHeight(1);
    return divider;
}

QString formatAmount(double amount)
{
    const QLocale locale(QLocale::Chinese, QLocale::China);
    return locale.toString(amount, 'f', 2);
}

QString formatSignedAmount(const Bill &bill)
{
    const QChar sign = bill.type == BillType::Income ? QLatin1Char('+') : QLatin1Char('-');
    return QStringLiteral("%1%2").arg(sign).arg(formatAmount(bill.amount));
}
