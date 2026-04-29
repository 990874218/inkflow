#include "dateheader.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

#include "utils/lunarcalendar.h"

DateHeader::DateHeader(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("DateHeader"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    m_dateBig = new QLabel(this);
    m_dateBig->setObjectName(QStringLiteral("DateBig"));
    root->addWidget(m_dateBig);

    m_subLine = new QLabel(this);
    m_subLine->setObjectName(QStringLiteral("DateSub"));
    root->addWidget(m_subLine);

    m_stats = new QLabel(this);
    m_stats->setObjectName(QStringLiteral("DateStats"));
    root->addWidget(m_stats);

    refreshDateText();

    auto *timer = new QTimer(this);
    timer->setInterval(60 * 1000);
    connect(timer, &QTimer::timeout, this, &DateHeader::refreshDateText);
    timer->start();
}

void DateHeader::setCounts(int total, int pending, int completed) {
    m_stats->setText(tr("未竟之事 %1 · 尘埃落定 %2 · 总计 %3").arg(pending).arg(completed).arg(total));
}

void DateHeader::refreshDateText() {
    const QDate d = QDate::currentDate();
    const QString weekday = QLocale().dayName(d.dayOfWeek(), QLocale::ShortFormat);

    m_dateBig->setText(QStringLiteral("%1.%2.%3  %4").arg(d.year()).arg(d.month(), 2, 10, QLatin1Char('0')).arg(d.day(), 2, 10, QLatin1Char('0')).arg(weekday));

    const QString lunar = LunarCalendar::lunarDateText(d);
    const QString term = LunarCalendar::solarTermText(d);
    if (!lunar.isEmpty() && !term.isEmpty()) {
        m_subLine->setText(QStringLiteral("%1 · %2").arg(lunar, term));
    } else if (!lunar.isEmpty()) {
        m_subLine->setText(lunar);
    } else if (!term.isEmpty()) {
        m_subLine->setText(term);
    } else {
        m_subLine->setText(tr("农历与节气（待完善）"));
    }
}

