#ifndef PERSIANMONTHITEM_H
#define PERSIANMONTHITEM_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <persiandatetime.h>

///
/// \brief The PersianMonthItem class
/// One Persian (Jalali) month, ready to render in a calendar grid.
/// All the date math is delegated to PersianDateTime — nothing is
/// re-implemented here (month length, month name, weekday of day 1, today).
///
class PersianMonthItem : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int year READ year CONSTANT)
    Q_PROPERTY(int month READ month CONSTANT)
    Q_PROPERTY(QString monthName READ monthName CONSTANT)
    Q_PROPERTY(QVariantList dayNames READ dayNames CONSTANT)
    Q_PROPERTY(int firstDayOffset READ firstDayOffset CONSTANT)
    Q_PROPERTY(int dayCount READ dayCount CONSTANT)
    Q_PROPERTY(QVariantList days READ days CONSTANT)
    Q_PROPERTY(bool isCurrentMonth READ isCurrentMonth CONSTANT)
    Q_PROPERTY(QString title READ title CONSTANT)

public:
    explicit PersianMonthItem(int persianYear, int persianMonth, QObject *parent = nullptr);

    int year() const;
    int month() const;
    QString monthName() const;
    QVariantList dayNames() const;
    int firstDayOffset() const;
    int dayCount() const;
    QVariantList days() const;
    bool isCurrentMonth() const;
    QString title() const;

    Q_INVOKABLE QVariantMap day(int persianDay) const;

private:
    int m_Year;
    int m_Month;
    QString m_MonthName;
    QVariantList m_DayNames;
    int m_FirstDayOffset;
    int m_DayCount;
    QVariantList m_Days;
    bool m_IsCurrentMonth;
};

#endif // PERSIANMONTHITEM_H
