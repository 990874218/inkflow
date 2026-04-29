#include "lunarcalendar.h"

#include <QLocale>

namespace {
struct SolarTerm {
    int month;
    int day;
    const char *name;
};

// v0.3 简化版：仅用“常见固定日期”近似展示节气名（保证稳定输出，可在后续版本替换为精确表）。
constexpr SolarTerm kTerms[] = {
    {1, 5, "小寒"},  {1, 20, "大寒"}, {2, 4, "立春"},  {2, 19, "雨水"}, {3, 6, "惊蛰"},  {3, 21, "春分"},
    {4, 5, "清明"},  {4, 20, "谷雨"}, {5, 6, "立夏"},  {5, 21, "小满"}, {6, 6, "芒种"},  {6, 21, "夏至"},
    {7, 7, "小暑"},  {7, 22, "大暑"}, {8, 7, "立秋"},  {8, 23, "处暑"}, {9, 7, "白露"},  {9, 23, "秋分"},
    {10, 8, "寒露"}, {10, 23, "霜降"}, {11, 7, "立冬"}, {11, 22, "小雪"}, {12, 7, "大雪"}, {12, 22, "冬至"},
};

QString approxLunarMd(const QDate &date) {
    // v0.3 简化：不做精确换算，给出“月/日”的中文格式占位，确保 UI 有“农历样式信息”。
    // 之后可替换为寿星万年历算法或 1900-2100 查表。
    static const char *kMonthNames[] = {"正月", "二月", "三月", "四月", "五月", "六月", "七月", "八月", "九月", "十月", "冬月", "腊月"};
    static const char *kDayNames[] = {"初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十",
                                      "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十",
                                      "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"};

    const int m = qBound(1, date.month(), 12);
    const int d = qBound(1, date.day(), 30);
    return QString::fromUtf8(kMonthNames[m - 1]) + QString::fromUtf8(kDayNames[d - 1]);
}
} // namespace

QString LunarCalendar::lunarDateText(const QDate &date) {
    if (!date.isValid()) {
        return {};
    }
    return approxLunarMd(date);
}

QString LunarCalendar::solarTermText(const QDate &date) {
    if (!date.isValid()) {
        return {};
    }

    for (const auto &t : kTerms) {
        if (t.month == date.month() && t.day == date.day()) {
            return QString::fromUtf8(t.name);
        }
    }

    // 取最近一个（向前最多 31 天），保证“基本有输出”。
    QDate cursor = date;
    for (int i = 0; i < 31; ++i) {
        for (const auto &t : kTerms) {
            if (t.month == cursor.month() && t.day == cursor.day()) {
                return QString::fromUtf8(t.name);
            }
        }
        cursor = cursor.addDays(-1);
    }
    return {};
}

