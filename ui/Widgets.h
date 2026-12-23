#pragma once

#include <QFrame>
#include <QString>
#include <QWidget>

#include "models/Bill.h"
#include "models/Category.h"

class QLabel;
class QMouseEvent;
class QScrollArea;
class QVBoxLayout;

// 通用圆角卡片：统一白底、圆角与阴影，页面内部只需往 contentLayout() 里加内容
class CardWidget : public QFrame
{
    Q_OBJECT
public:
    explicit CardWidget(QWidget *parent = nullptr);

    QVBoxLayout *contentLayout() const { return m_contentLayout; }

private:
    QVBoxLayout *m_contentLayout = nullptr;
};

// 分类圆形徽标：把 Category::icon 中的文字画在浅色圆底上
class CategoryBadge : public QWidget
{
    Q_OBJECT
public:
    explicit CategoryBadge(QWidget *parent = nullptr);

    void setCategory(const Category &category);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_glyph;
    int m_colorIndex = 0;
};

// 单条账单行：首页「最近账单」和账单列表共用
class BillRow : public QFrame
{
    Q_OBJECT
public:
    explicit BillRow(const Bill &bill, const Category &category, bool clickable = false,
                     QWidget *parent = nullptr);

    int billId() const { return m_bill.id; }

signals:
    void clicked(int billId);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    Bill m_bill;
    bool m_clickable = false;
};

// 把页面内容包成可纵向滚动的区域（隐藏横向滚动条）
QScrollArea *createPageScroll(QWidget *content, QWidget *parent = nullptr);

// 文本工具
QLabel *createLabel(const QString &text, const char *role = nullptr, QWidget *parent = nullptr);
QLabel *createSectionTitle(const QString &text, QWidget *parent = nullptr);
QFrame *createDivider(QWidget *parent = nullptr);

// 金额格式化：8600 -> "8,600.00"
QString formatAmount(double amount);
// 带收支符号：收入 "+8,600.00"，支出 "-32.50"
QString formatSignedAmount(const Bill &bill);
