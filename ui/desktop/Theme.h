#pragma once

#include <QColor>
#include <QString>

// 桌面端主题：浅色 / 深色两套 QSS，图表用同一组语义色，保证切换后视觉一致。
namespace Theme {

bool isDark();
void setDark(bool enabled);
void apply();

QColor text();       // 主文字
QColor muted();      // 次级文字
QColor grid();       // 图表网格线
QColor card();       // 卡片底色
QColor green();      // 收入 / 主色
QColor red();        // 支出
QColor blue();
QColor purple();

QString money(double amount);

} // namespace Theme
