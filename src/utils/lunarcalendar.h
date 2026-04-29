#pragma once

#include <QDate>
#include <QString>

class LunarCalendar final {
public:
    static QString lunarDateText(const QDate &date);
    static QString solarTermText(const QDate &date);
};

