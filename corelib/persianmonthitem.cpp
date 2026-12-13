#include "persianmonthitem.h"
#include <persiandayofweek.h>

PersianMonthItem::PersianMonthItem(int persianYear, int persianMonth, QObject *parent)
    : QObject(parent)
    , m_Year(persianYear)
    , m_Month(persianMonth)
{
    // First day of the month at midnight — all the math below comes from PersianDateTime.
    PersianDateTime firstOfDay(m_Year, m_Month, 1, 0, 0, 0);

    m_MonthName = firstOfDay.monthName();
    m_DayCount = firstOfDay.getMonthDays();

    // Weekday of day 1, Persian style: 0 = شنبه ... 6 = جمعه.
    // Qt's QDate::dayOfWeek(): Monday=1 ... Sunday=7, so Saturday=6, Sunday=7.
    // Map: persianIndex = (qtDayOfWeek + 1) % 7  → Sat(6)->0, Sun(7)->1, Mon(1)->2 ... Fri(5)->6.
    int qtDayOfWeek = firstOfDay.date().date().dayOfWeek();
    m_FirstDayOffset = (qtDayOfWeek + 1) % 7;

    // Fixed day-name row, شنبه first (same order the old JS grid used).
    m_DayNames = QVariantList{
        QStringLiteral("شنبه"),
        QStringLiteral("یکشنبه"),
        QStringLiteral("دوشنبه"),
        QStringLiteral("سه شنبه"),
        QStringLiteral("چهارشنبه"),
        QStringLiteral("پنج شنبه"),
        QStringLiteral("جمعه")
    };

    // Today, for highlight + current-month flag.
    PersianDateTime *today = PersianDateTime::now();
    bool isTodayMonth = (today->year() == m_Year && today->month() == m_Month);
    int todayDay = today->day();
    today->deleteLater();
    m_IsCurrentMonth = isTodayMonth;

    // Precompute the whole grid: leading blanks + one cell per day.
    // Cell map: { day, weekDay, isToday, isEmpty }
    for (int i = 0; i < m_FirstDayOffset; ++i) {
        QVariantMap emptyCell;
        emptyCell.insert(QStringLiteral("day"), 0);
        emptyCell.insert(QStringLiteral("weekDay"), i);
        emptyCell.insert(QStringLiteral("isToday"), false);
        emptyCell.insert(QStringLiteral("isEmpty"), true);
        emptyCell.insert(QStringLiteral("text"), QString());
        m_Days.append(emptyCell);
    }

    for (int d = 1; d <= m_DayCount; ++d) {
        QVariantMap cell;
        cell.insert(QStringLiteral("day"), d);
        cell.insert(QStringLiteral("weekDay"), (m_FirstDayOffset + d - 1) % 7);
        cell.insert(QStringLiteral("isToday"), isTodayMonth && d == todayDay);
        cell.insert(QStringLiteral("isEmpty"), false);
        cell.insert(QStringLiteral("text"),
                    PersianDateTime::toPersianNumber(QString::number(d)));
        m_Days.append(cell);
    }
}

int PersianMonthItem::year() const { return m_Year; }
int PersianMonthItem::month() const { return m_Month; }
QString PersianMonthItem::monthName() const { return m_MonthName; }
QVariantList PersianMonthItem::dayNames() const { return m_DayNames; }
int PersianMonthItem::firstDayOffset() const { return m_FirstDayOffset; }
int PersianMonthItem::dayCount() const { return m_DayCount; }
QVariantList PersianMonthItem::days() const { return m_Days; }
bool PersianMonthItem::isCurrentMonth() const { return m_IsCurrentMonth; }

QString PersianMonthItem::title() const
{
    // Persian digits, computed on the C++ side so QML needs no conversion logic.
    return m_MonthName + QStringLiteral(" ")
            + PersianDateTime::toPersianNumber(QString::number(m_Year));
}

QVariantMap PersianMonthItem::day(int persianDay) const
{
    if (persianDay < 1 || persianDay > m_DayCount)
        return QVariantMap();
    return m_Days.at(m_FirstDayOffset + persianDay - 1).toMap();
}
