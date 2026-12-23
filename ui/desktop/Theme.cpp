#include "ui/desktop/Theme.h"

#include <QApplication>
#include <QFile>
#include <QLocale>

namespace {

bool g_dark = false;

QString readQss(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    return QString::fromUtf8(file.readAll());
}

} // namespace

namespace Theme {

bool isDark() { return g_dark; }

void apply()
{
    const QString qss = readQss(g_dark ? QStringLiteral(":/styles/dark.qss")
                                       : QStringLiteral(":/styles/main.qss"));
    if (!qss.isEmpty())
        qApp->setStyleSheet(qss);
}

void setDark(bool enabled)
{
    g_dark = enabled;
    apply();
}

QColor text()    { return g_dark ? QColor(0xE9, 0xF0, 0xEB) : QColor(0x26, 0x35, 0x2F); }
QColor muted()   { return g_dark ? QColor(0x9A, 0xAC, 0xA1) : QColor(0x92, 0x9D, 0x96); }
QColor grid()    { return g_dark ? QColor(0x39, 0x4A, 0x43) : QColor(0xEC, 0xF1, 0xED); }
QColor card()    { return g_dark ? QColor(0x24, 0x31, 0x2C) : QColor(0xFF, 0xFF, 0xFF); }
QColor green()   { return QColor(0x79, 0xBF, 0xA3); }
QColor red()     { return QColor(0xE7, 0x8A, 0x72); }
QColor blue()    { return QColor(0x8F, 0xB6, 0xD9); }
QColor purple()  { return QColor(0xC9, 0xA7, 0xD6); }

QString money(double amount)
{
    return QLocale(QLocale::Chinese, QLocale::China).toString(amount, 'f', 2);
}

} // namespace Theme
