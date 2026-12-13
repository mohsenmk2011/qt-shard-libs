#ifndef PERSIANDATETIME_H
#define PERSIANDATETIME_H

#include <QObject>
#include <QDateTime>
#include <QDate>
#include <QLocale>
#include <QCalendar>
#include <QRegularExpression>
#include <QVariantMap>
#include <QVariantList>
#include <QDebug>
#include <persiandayofweek.h>

///
/// \brief The PersianDateTime class
/// C++/Qt port of MD.PersianDateTime (C#) by Mohammad Dayyan, @mdssoft
/// Jalali (Shamsi) date and time built on QDateTime + QCalendar(Jalali).
///
class PersianDateTime : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int day READ day CONSTANT)
    Q_PROPERTY(int month READ month CONSTANT)
    Q_PROPERTY(int year READ year CONSTANT)

    Q_PROPERTY(QString monthName READ monthName CONSTANT)
    Q_PROPERTY(QString longMonthName READ longMonthName CONSTANT)
    Q_PROPERTY(QString weekName READ weekName CONSTANT)
    Q_PROPERTY(QString shortWeekName READ shortWeekName CONSTANT)
    Q_PROPERTY(QString longDayOfWeekName READ longDayOfWeekName CONSTANT)
    Q_PROPERTY(QString shortDayOfWeekName READ shortDayOfWeekName CONSTANT)
    Q_PROPERTY(QString persianAmPm READ persianAmPm CONSTANT)

    Q_PROPERTY(QString shortTimeOfDay READ shortTimeOfDay CONSTANT)
    Q_PROPERTY(QString longTimeOfDay READ longTimeOfDay CONSTANT)
    Q_PROPERTY(QString timeOfDay READ timeOfDay CONSTANT)

    Q_PROPERTY(bool persianNumber READ persianNumber WRITE setPersianNumber NOTIFY persianNumberChanged)
    Q_PROPERTY(QDateTime date READ date WRITE setDate NOTIFY dateChanged)

public:
    explicit PersianDateTime(QObject *parent = nullptr);
    PersianDateTime(QDateTime dateTime);
    PersianDateTime(int persianYear,int persianMonth,int persianDay);
    PersianDateTime(int persianYear,int persianMonth,int persianDay,int hour, int minute, int second);
    PersianDateTime(int persianYear,int persianMonth,int persianDay,int hour, int minute, int second, int millisecond);

    enum class TextFormats : unsigned int
    {
        ///
        /// Format Like: 18:27
        ///
        ShortTime=0,

        ///
        /// Format Like: 12:15:18
        ///
        ShortTimeOfDay=1,

        ///
        /// Format Like: 1400.9.29
        ///
        ShortDate=2,

        ///
        /// Format Like: 1400.9.29 12:15
        ///
        ShortDateTime=3,
    };
    Q_ENUM(TextFormats)

    // ---------- core getters ----------
    int day();
    int month();
    int year();
    int shortYear();

    int hour();
    int shortHour();
    int minute();
    int second();
    int msec();

    int getMonthDays();
    int dayOfYear();
    int weekOfYear();
    int weekOfMonth();

    bool isLeapYear();
    bool isToday();
    bool isYesterday();
    bool isTomorrow();

    QString monthName();
    QString longMonthName();
    QString weekName();
    QString shortWeekName();
    QString longDayOfWeekName();
    QString shortDayOfWeekName();
    QString persianAmPm();

    // ---------- static helpers ----------
    Q_INVOKABLE static QString persianMonthName(int monthNumber);
    Q_INVOKABLE static bool isChristianDate(const QString &inputString);
    Q_INVOKABLE static QString toPersianNumber(QString input);
    Q_INVOKABLE static QString toEnglishNumber(QString input);

    // ---------- parsing ----------
    Q_INVOKABLE static PersianDateTime* parse(const QString &persianDateTimeInString, const QString &dateSeparatorPattern = QStringLiteral("\\/|-"));
    Q_INVOKABLE static bool tryParse(const QString &persianDateTimeInString, PersianDateTime **result, const QString &dateSeparatorPattern = QStringLiteral("\\/|-"));
    Q_INVOKABLE static PersianDateTime* parse(int numericPersianDate);
    Q_INVOKABLE static bool tryParse(int numericPersianDate, PersianDateTime **result);
    Q_INVOKABLE static PersianDateTime* parseLong(qlonglong numericPersianDateTime);
    Q_INVOKABLE static bool tryParseLong(qlonglong numericPersianDateTime, PersianDateTime **result);

    // ---------- formatting ----------
    Q_INVOKABLE QString toString(PersianDateTime::TextFormats format);
    Q_INVOKABLE QString toString(const QString &format = QString());
    Q_INVOKABLE QString shortDate(QChar seperator=QLatin1Char('/'));

    QString shortTimeOfDay();
    QString longTimeOfDay();
    QString timeOfDay();
    QString shortTime();

    QString toShortDateString();
    QString toShortDate1String();
    QString toLongDateString();
    QString toLongDateTimeString();
    QString toShortDateTimeString();
    QString toShortTimeString();
    QString toLongTimeString();
    QString elapsedTime();

    int toShortDateInt();
    qlonglong toLongDateTimeInt();
    int toTimeInt();
    short toTimeShort();
    int toEpochTime();

    // ---------- arithmetic (return new instances) ----------
    Q_INVOKABLE PersianDateTime* addSeconds(qlonglong seconds);
    Q_INVOKABLE PersianDateTime* addMilliseconds(qlonglong milliseconds);
    Q_INVOKABLE PersianDateTime* addMinutes(int minutes);
    Q_INVOKABLE PersianDateTime* addHours(int hours);
    Q_INVOKABLE PersianDateTime* addDays(int days);
    Q_INVOKABLE PersianDateTime* addMonths(int months);
    Q_INVOKABLE PersianDateTime* addYears(int years);
    Q_INVOKABLE PersianDateTime* setTime(int hour, int minute, int second = 0, int millisecond = 0);
    Q_INVOKABLE PersianDateTime* getFirstDayOfWeek();
    Q_INVOKABLE PersianDateTime* getPersianWeekend();
    Q_INVOKABLE PersianDateTime* getPersianDateOfLastDayOfMonth();
    Q_INVOKABLE PersianDateTime* getPersianDateOfLastDayOfYear();
    Q_INVOKABLE qlonglong subtract(PersianDateTime *other); // milliseconds

    // ---------- differences ----------
    Q_INVOKABLE int monthDifference(QDateTime dateTime);
    Q_INVOKABLE int differenceQuarter(QDateTime targetDateTime);

    // ---------- Hijri ----------
    Q_INVOKABLE QVariantMap toHijri(int hijriAdjustment = 0);
    Q_INVOKABLE QVariantList getStartDayOfRamadan(int hijriAdjustment);

    // ---------- misc ----------
    int dayOfWeek();
    QDateTime date();
    void setDate(QDateTime d);
    bool persianNumber();
    void setPersianNumber(bool value);
    static PersianDateTime *now();

signals:
    void dateChanged();
    void persianNumberChanged();

private:
    PersianDateTime *clone(QDateTime newDateTime);
    int hijriAdjustmentToDate(int hijriAdjustment) const;
    static QCalendar calendar();
    static QCalendar hijriCalendar(int hijriAdjustment);

    bool m_PersianNumber;
    QDateTime m_DateTime;
    QCalendar m_Calendar;
};

#endif // PERSIANDATETIME_H
