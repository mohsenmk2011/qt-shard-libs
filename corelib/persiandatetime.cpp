#include "persiandatetime.h"

#include <QTime>

QCalendar PersianDateTime::calendar()
{
    return QCalendar(QCalendar::System::Jalali);
}

QCalendar PersianDateTime::hijriCalendar(int hijriAdjustment)
{
    QCalendar calendar(QCalendar::System::IslamicCivil);
    // QCalendar has no HijriAdjustment; emulate it by shifting the date.
    return calendar;
}

int PersianDateTime::hijriAdjustmentToDate(int hijriAdjustment) const
{
    return hijriAdjustment; // days
}

PersianDateTime::PersianDateTime(QObject *parent): QObject(parent)
{
    m_Calendar = calendar();
    m_PersianNumber = false;
    m_DateTime = QDateTime();
}

PersianDateTime::PersianDateTime(QDateTime dateTime) : PersianDateTime()
{
    setDate(dateTime);
}

PersianDateTime::PersianDateTime(int persianYear, int persianMonth, int persianDay) : PersianDateTime()
{
    m_DateTime = QDateTime(m_Calendar.dateFromParts(persianYear,persianMonth,persianDay), QTime());
}

PersianDateTime::PersianDateTime(int persianYear, int persianMonth, int persianDay, int hour, int minute, int second)
    : PersianDateTime(persianYear, persianMonth, persianDay, hour, minute, second, 0)
{
}

PersianDateTime::PersianDateTime(int persianYear, int persianMonth, int persianDay, int hour, int minute, int second, int millisecond)
    : PersianDateTime()
{
    m_DateTime = QDateTime(m_Calendar.dateFromParts(persianYear,persianMonth,persianDay), QTime(hour,minute,second,millisecond));
}

// ---------- core getters ----------

int PersianDateTime::year()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    QCalendar::YearMonthDay ymd = m_Calendar.partsFromDate(m_DateTime.date());
    return ymd.year;
}

int PersianDateTime::shortYear()
{
    return year()%100;
}

int PersianDateTime::hour()
{
    return m_DateTime.time().hour();
}

int PersianDateTime::shortHour()
{
    int h = hour() % 12;
    return h == 0 ? 12 : h;
}

int PersianDateTime::minute()
{
    return m_DateTime.time().minute();
}

int PersianDateTime::second()
{
    return m_DateTime.time().second();
}

int PersianDateTime::msec()
{
    return m_DateTime.time().msec();
}

int PersianDateTime::getMonthDays()
{
    switch (month()) {
    case 1: case 2: case 3: case 4: case 5: case 6: return 31;
    case 7: case 8: case 9: case 10: case 11: return 30;
    case 12: return isLeapYear() ? 30 : 29;
    default: return 0;
    }
}

int PersianDateTime::dayOfYear()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    return m_DateTime.date().dayOfYear(m_Calendar);
}

int PersianDateTime::weekOfYear()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    // weeks start on Saturday, like PersianCalendar.GetWeekOfYear(FirstDay, Saturday)
    QDate jan1 = m_Calendar.dateFromParts(year(), 1, 1);
    int dayIndex = m_Calendar.dayOfWeek(jan1); // 1=Monday..7=Sunday in Qt
    // map to Persian day index: Saturday=0..Friday=6
    int satAnchoredStart = (dayIndex + 1) % 7;
    int dayOfYearIndex = dayOfYear() - 1;
    return (dayOfYearIndex + satAnchoredStart) / 7 + 1;
}

int PersianDateTime::weekOfMonth()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    PersianDateTime firstOfMonth(QDateTime(m_DateTime.date().addDays(1 - day()), QTime()));
    firstOfMonth.setPersianNumber(m_PersianNumber);
    return weekOfYear() - firstOfMonth.weekOfYear() + 1;
}

bool PersianDateTime::isLeapYear()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return false;
    }
    return m_Calendar.isLeapYear(year());
}

bool PersianDateTime::isTomorrow()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return false;
    }
    QDateTime today = QDateTime::currentDateTime();
    return today.daysTo(m_DateTime) == 1;
}

bool PersianDateTime::isYesterday()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return false;
    }
    QDateTime today = QDateTime::currentDateTime();
    return m_DateTime.daysTo(today) == 1;
}

bool PersianDateTime::isToday()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return false;
    }
    QDateTime today = QDateTime::currentDateTime();
    return m_DateTime.daysTo(today) == 0;
}

int PersianDateTime::month()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    QCalendar::YearMonthDay ymd = m_Calendar.partsFromDate(m_DateTime.date());
    return ymd.month;
}

int PersianDateTime::day()
{
    if(!m_DateTime.isValid() || m_DateTime.isNull()){
        return 0;
    }
    QCalendar::YearMonthDay ymd = m_Calendar.partsFromDate(m_DateTime.date());
    return ymd.day;
}

int PersianDateTime::dayOfWeek()
{
    return m_Calendar.dayOfWeek(m_DateTime.date());
}

QDateTime PersianDateTime::date()
{
    return m_DateTime;
}

void PersianDateTime::setDate(QDateTime d)
{
    if(!d.isValid() || d.isNull()){
        return;
    }
    if(m_DateTime != d){
        m_DateTime = d;
        emit dateChanged();
    }
}

bool PersianDateTime::persianNumber()
{
    return m_PersianNumber;
}

void PersianDateTime::setPersianNumber(bool value)
{
    if(m_PersianNumber != value){
        m_PersianNumber = value;
        emit persianNumberChanged();
    }
}

PersianDateTime* PersianDateTime::now()
{
    return new PersianDateTime(QDateTime::currentDateTime());
}

// ---------- names ----------

QString PersianDateTime::monthName()
{
    QLocale iran(QLocale::Persian, QLocale::Iran);
    return m_Calendar.monthName(iran, month());
}

QString PersianDateTime::longMonthName()
{
    static const QStringList names = {
        QStringLiteral(""),
        QStringLiteral("فروردین"), QStringLiteral("اردیبهشت"), QStringLiteral("خرداد"),
        QStringLiteral("تیر"), QStringLiteral("مرداد"), QStringLiteral("شهریور"),
        QStringLiteral("مهر"), QStringLiteral("آبان"), QStringLiteral("آذر"),
        QStringLiteral("دی"), QStringLiteral("بهمن"), QStringLiteral("اسفند")
    };
    if(month() < 1 || month() > 12) return QString();
    return names[month()];
}

QString PersianDateTime::persianMonthName(int monthNumber)
{
    static const QStringList names = {
        QStringLiteral(""),
        QStringLiteral("فروردین"), QStringLiteral("اردیبهشت"), QStringLiteral("خرداد"),
        QStringLiteral("تیر"), QStringLiteral("مرداد"), QStringLiteral("شهریور"),
        QStringLiteral("مهر"), QStringLiteral("آبان"), QStringLiteral("آذر"),
        QStringLiteral("دی"), QStringLiteral("بهمن"), QStringLiteral("اسفند")
    };
    if(monthNumber < 1 || monthNumber > 12) return QString();
    return names[monthNumber];
}

QString PersianDateTime::weekName()
{
    QLocale iran(QLocale::Persian, QLocale::Iran);
    return m_Calendar.weekDayName(iran, dayOfWeek());
}

QString PersianDateTime::shortWeekName()
{
    QLocale iran(QLocale::Persian, QLocale::Iran);
    return m_Calendar.weekDayName(iran, dayOfWeek(), QLocale::FormatType::ShortFormat);
}

QString PersianDateTime::longDayOfWeekName()
{
    static const QStringList names = {
        QStringLiteral("شنبه"), QStringLiteral("یکشنبه"), QStringLiteral("دوشنبه"),
        QStringLiteral("سه شنبه"), QStringLiteral("چهارشنبه"), QStringLiteral("پنج شنبه"),
        QStringLiteral("جمعه")
    };
    // Qt dayOfWeek: 1=Monday .. 7=Sunday; Persian index: Saturday=0..Friday=6
    static const int persianIndexByQtDay[8] = {0, 2, 3, 4, 5, 6, 0, 1};
    int qtDay = dayOfWeek(); // 1..7
    return names[persianIndexByQtDay[qtDay]];
}

QString PersianDateTime::shortDayOfWeekName()
{
    static const QStringList names = {
        QStringLiteral("ش"), QStringLiteral("ی"), QStringLiteral("د"),
        QStringLiteral("س"), QStringLiteral("چ"), QStringLiteral("پ"),
        QStringLiteral("ج")
    };
    static const int persianIndexByQtDay[8] = {0, 2, 3, 4, 5, 6, 0, 1};
    int qtDay = dayOfWeek();
    return names[persianIndexByQtDay[qtDay]];
}

QString PersianDateTime::persianAmPm()
{
    QTime t = m_DateTime.time();
    return t.hour() < 12 ? QStringLiteral("ق.ظ") : QStringLiteral("ب.ظ");
}

// ---------- static helpers ----------

bool PersianDateTime::isChristianDate(const QString &inputString)
{
    static const QStringList gregorianWeekDayNames = {
        QStringLiteral("monday"), QStringLiteral("tuesday"), QStringLiteral("wednesday"),
        QStringLiteral("thursday"), QStringLiteral("friday"), QStringLiteral("saturday"),
        QStringLiteral("sunday")
    };
    static const QStringList gregorianMonthNames = {
        QStringLiteral("january"), QStringLiteral("february"), QStringLiteral("march"),
        QStringLiteral("april"), QStringLiteral("may"), QStringLiteral("june"),
        QStringLiteral("july"), QStringLiteral("august"), QStringLiteral("september"),
        QStringLiteral("october"), QStringLiteral("november"), QStringLiteral("december")
    };
    static const QStringList pmAm = { QStringLiteral("pm"), QStringLiteral("am") };

    const QString lower = inputString.toLower();

    for(const QString &weekDay : gregorianWeekDayNames)
        if(lower.contains(weekDay)) return true;

    for(const QString &month : gregorianMonthNames)
        if(lower.contains(month)) return true;

    for(const QString &item : pmAm)
        if(lower.contains(item)) return true;

    // years like 18xx..99xx (Gregorian range)
    return QRegularExpression(QStringLiteral("(1[8-9]|[2-9][0-9])\\d{2}")).match(lower).hasMatch();
}

// ---------- digit conversion ----------

QString PersianDateTime::toPersianNumber(QString input)
{
    if(input.isEmpty()) return input;
    input = input.replace(QLatin1String("ي"), QStringLiteral("ی"))
                 .replace(QLatin1String("ك"), QStringLiteral("ک"));
    static const QChar persianDigits[10] = {
        QChar(0x06F0), QChar(0x06F1), QChar(0x06F2), QChar(0x06F3), QChar(0x06F4),
        QChar(0x06F5), QChar(0x06F6), QChar(0x06F7), QChar(0x06F8), QChar(0x06F9)
    };
    for(int i = 0; i <= 9; ++i){
        input.replace(QChar('0' + i), persianDigits[i]);
    }
    return input;
}

QString PersianDateTime::toEnglishNumber(QString input)
{
    if(input.isEmpty()) return input;
    input = input.replace(QLatin1String("ي"), QStringLiteral("ی"))
                 .replace(QLatin1String("ك"), QStringLiteral("ک"))
                 .remove(QLatin1Char(','));
    for(int i = 0; i <= 9; ++i){
        input.replace(QChar(0x06F0 + i), QChar('0' + i)); // Extended Arabic-Indic
        input.replace(QChar(0x0660 + i), QChar('0' + i)); // Arabic-Indic
    }
    return input;
}

// ---------- formatting ----------

QString PersianDateTime::shortDate(QChar seperator)
{
    QString result = QStringLiteral("%1%2%3%4%5")
        .arg(year(), 4, 10, QChar('0'))
        .arg(seperator)
        .arg(month(), 2, 10, QChar('0'))
        .arg(seperator)
        .arg(day(), 2, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toString(PersianDateTime::TextFormats format)
{
    switch (format) {
    case PersianDateTime::TextFormats::ShortTime:
        return m_DateTime.time().toString(QStringLiteral("HH:mm"));
    case PersianDateTime::TextFormats::ShortTimeOfDay:
        return m_DateTime.time().toString(QStringLiteral("HH:mm:ss"));
    case PersianDateTime::TextFormats::ShortDate:
        return shortDate(QLatin1Char('.'));
    case PersianDateTime::TextFormats::ShortDateTime:
        return shortDate(QLatin1Char('.')) + QLatin1Char(' ') + m_DateTime.toString(QStringLiteral("HH:mm:ss"));
    default:
        return m_DateTime.time().toString(QStringLiteral("HH:mm"));
    }
}

QString PersianDateTime::toString(const QString &format)
{
    QString fmt = format;
    if(fmt.trimmed().isEmpty()) fmt = QStringLiteral("yyyy/MM/dd   HH:mm:ss");
    QString dateTimeString = fmt.trimmed();

    dateTimeString.replace(QStringLiteral("yyyy"), QString::number(year()));
    dateTimeString.replace(QStringLiteral("yy"), QStringLiteral("%1").arg(shortYear(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("MMMM"), longMonthName());
    dateTimeString.replace(QStringLiteral("MM"), QStringLiteral("%1").arg(month(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("M"), QString::number(month()));
    dateTimeString.replace(QStringLiteral("dddd"), longDayOfWeekName());
    dateTimeString.replace(QStringLiteral("dd"), QStringLiteral("%1").arg(day(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("d"), QString::number(day()));
    dateTimeString.replace(QStringLiteral("HH"), QStringLiteral("%1").arg(hour(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("H"), QString::number(hour()));
    dateTimeString.replace(QStringLiteral("hh"), QStringLiteral("%1").arg(shortHour(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("h"), QString::number(shortHour()));
    dateTimeString.replace(QStringLiteral("mm"), QStringLiteral("%1").arg(minute(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("m"), QString::number(minute()));
    dateTimeString.replace(QStringLiteral("ss"), QStringLiteral("%1").arg(second(), 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("s"), QString::number(second()));
    dateTimeString.replace(QStringLiteral("fff"), QStringLiteral("%1").arg(msec(), 3, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("ff"), QStringLiteral("%1").arg(msec()/10, 2, 10, QChar('0')));
    dateTimeString.replace(QStringLiteral("f"), QString::number(msec()/100));
    dateTimeString.replace(QStringLiteral("tt"), persianAmPm());
    dateTimeString.replace(QStringLiteral("t"), persianAmPm().left(1));

    if(m_PersianNumber) return toPersianNumber(dateTimeString);
    return dateTimeString;
}

QString PersianDateTime::timeOfDay()
{
    QString result = QStringLiteral("%1:%2:%3:%4")
        .arg(hour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(second(), 2, 10, QChar('0'))
        .arg(msec(), 3, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::longTimeOfDay()
{
    QString result = QStringLiteral("ساعت %1:%2:%3:%4 %5")
        .arg(shortHour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(second(), 2, 10, QChar('0'))
        .arg(msec(), 3, 10, QChar('0'))
        .arg(persianAmPm());
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::shortTimeOfDay()
{
    QString result = QStringLiteral("%1:%2:%3 %4")
        .arg(shortHour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(second(), 2, 10, QChar('0'))
        .arg(persianAmPm());
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::shortTime()
{
    return m_DateTime.time().toString(QStringLiteral("HH:mm"));
}

QString PersianDateTime::toShortDateString()
{
    return shortDate();
}

QString PersianDateTime::toShortDate1String()
{
    QString result = QStringLiteral("%1 %2 %3 %4")
        .arg(shortDayOfWeekName())
        .arg(day(), 2, 10, QChar('0'))
        .arg(longMonthName())
        .arg(shortYear(), 2, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toLongDateString()
{
    QString result = QStringLiteral("%1، %2 %3 %4")
        .arg(longDayOfWeekName())
        .arg(day(), 2, 10, QChar('0'))
        .arg(longMonthName())
        .arg(year(), 4, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toLongDateTimeString()
{
    QString result = QStringLiteral("%1، %2 %3 %4 ساعت %5:%6:%7")
        .arg(longDayOfWeekName())
        .arg(day(), 2, 10, QChar('0'))
        .arg(longMonthName())
        .arg(year(), 4, 10, QChar('0'))
        .arg(hour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(second(), 2, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toShortDateTimeString()
{
    QString result = QStringLiteral("%1، %2 %3 %4 %5:%6")
        .arg(longDayOfWeekName())
        .arg(day(), 2, 10, QChar('0'))
        .arg(longMonthName())
        .arg(year(), 4, 10, QChar('0'))
        .arg(hour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toShortTimeString()
{
    QString result = QStringLiteral("%1:%2 %3")
        .arg(shortHour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(persianAmPm());
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::toLongTimeString()
{
    QString result = QStringLiteral("%1:%2:%3")
        .arg(hour(), 2, 10, QChar('0'))
        .arg(minute(), 2, 10, QChar('0'))
        .arg(second(), 2, 10, QChar('0'));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

QString PersianDateTime::elapsedTime()
{
    QDateTime nowDt = QDateTime::currentDateTime();
    qint64 totalSeconds = m_DateTime.secsTo(nowDt);
    qint64 totalMinutes = totalSeconds / 60;
    qint64 totalHours = totalSeconds / 3600;
    double totalDays = totalSeconds / 86400.0;

    QString result;
    if(totalDays > 90){
        return toShortDateTimeString();
    }
    else if(totalDays > 30)
        result = QStringLiteral("%1 ماه قبل").arg(int(totalDays / 30));
    else if(totalDays >= 1)
        result = QStringLiteral("%1 روز قبل").arg(int(totalDays));
    else if(totalHours >= 1)
        result = QStringLiteral("%1 ساعت قبل").arg(int(totalHours));
    else
        result = QStringLiteral("%1 دقیقه قبل").arg(qMax<qint64>(1, totalMinutes));
    if(m_PersianNumber) return toPersianNumber(result);
    return result;
}

// ---------- numeric forms ----------

int PersianDateTime::toShortDateInt()
{
    return year() * 10000 + month() * 100 + day();
}

qlonglong PersianDateTime::toLongDateTimeInt()
{
    return qlonglong(year()) * 10000000000000LL
         + qlonglong(month()) * 100000000000LL
         + qlonglong(day()) * 1000000000LL
         + qlonglong(hour()) * 10000000LL
         + qlonglong(minute()) * 100000LL
         + qlonglong(second()) * 1000LL
         + qlonglong(msec());
}

int PersianDateTime::toTimeInt()
{
    return hour() * 10000 + minute() * 100 + second();
}

short PersianDateTime::toTimeShort()
{
    return short(hour() * 100 + minute());
}

int PersianDateTime::toEpochTime()
{
    return int(QDateTime(QDate(1970, 1, 1), QTime(0, 0)).secsTo(m_DateTime));
}

// ---------- parsing ----------

PersianDateTime* PersianDateTime::parse(const QString &persianDateTimeInString, const QString &dateSeparatorPattern)
{
    QString input = toEnglishNumber(persianDateTimeInString);
    bool containMonthSeparator = input.indexOf(QLatin1Char('\\')) > -1 ||
                                 QRegularExpression(dateSeparatorPattern).match(input).hasMatch();

    input = input.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "))
                 .replace(QLatin1Char(' '), QLatin1Char('-'))
                 .replace(QLatin1Char('\\'), QLatin1Char('-'));

    input.replace(QRegularExpression(dateSeparatorPattern), QStringLiteral("-"));
    input = input.replace(QStringLiteral("ك"), QStringLiteral("ک")).replace(QStringLiteral("ي"), QStringLiteral("ی"));
    input = QStringLiteral("-%1-").arg(input);

    int amPmEnum = -1; // -1 none, 0 AM, 1 PM
    if(input.contains(QStringLiteral("ق.ظ"), Qt::CaseInsensitive))
        amPmEnum = 0;
    else if(input.contains(QStringLiteral("ب.ظ"), Qt::CaseInsensitive))
        amPmEnum = 1;

    int numericHour = 0, numericMinute = 0, numericSecond = 0, numericMillisecond = 0;

    if(input.contains(QLatin1Char(':')))
    {
        input.replace(QRegularExpression(QStringLiteral("-*:-*")), QStringLiteral(":"));
        auto hourMatch = QRegularExpression(QStringLiteral("(?<=-)\\d{1,2}(?=:)")).match(input);
        auto minuteMatch = QRegularExpression(QStringLiteral("(?<=-\\d{1,2}:)\\d{1,2}(?=:?)")).match(input);
        if(hourMatch.hasMatch()) numericHour = hourMatch.captured(0).toInt();
        if(minuteMatch.hasMatch()) numericMinute = minuteMatch.captured(0).toInt();

        if(input.count(QLatin1Char(':')) > 1)
        {
            auto secondMatch = QRegularExpression(QStringLiteral("(?<=-\\d{1,2}:\\d{1,2}:)\\d{1,2}")).match(input);
            if(secondMatch.hasMatch()) numericSecond = secondMatch.captured(0).toInt();
            auto msMatch = QRegularExpression(QStringLiteral("(?<=-\\d{1,2}:\\d{1,2}:\\d{1,2}:)\\d{1,4}")).match(input);
            if(msMatch.hasMatch()) numericMillisecond = msMatch.captured(0).toInt();
        }
    }

    int numericYear = 0, numericMonth = 0, numericDay = 0;

    if(containMonthSeparator)
    {
        QString month = QRegularExpression(QStringLiteral("(?<=\\d{2,4}-)\\d{1,2}(?=-\\d{1,2}-\\d{1,2}(?!-\\d{1,2}:))")).match(input).captured(0);
        if(month.isEmpty())
            month = QRegularExpression(QStringLiteral("(?<=\\d{2,4}-)\\d{1,2}(?=-\\d{1,2}[^:])")).match(input).captured(0);
        if(month.isEmpty())
            return nullptr;

        QString day = QRegularExpression(QStringLiteral("(?<=\\d{2,4}-\\d{1,2}-)\\d{1,2}(?=-)")).match(input).captured(0);
        if(day.isEmpty())
            return nullptr;

        QString year = QRegularExpression(QStringLiteral("(?<=-)\\d{2,4}(?=-\\d{1,2}-\\d{1,2})")).match(input).captured(0);
        if(year.isEmpty())
            return nullptr;

        numericYear = year.toInt();
        numericMonth = month.toInt();
        numericDay = day.toInt();
    }
    else
    {
        // month name lookup
        for(int m = 1; m <= 12; ++m)
        {
            QString name = persianMonthName(m);
            if(input.contains(name)){
                numericMonth = m;
                break;
            }
        }
        if(numericMonth == 0)
            return nullptr;

        auto dayMatch = QRegularExpression(QStringLiteral("(?<=-)\\d{1,2}(?=-)")).match(input);
        if(!dayMatch.hasMatch())
            return nullptr;
        numericDay = dayMatch.captured(0).toInt();
        input.replace(QRegularExpression(QStringLiteral("(?<=-)%1(?=-)").arg(dayMatch.captured(0))), QString());

        auto yearMatch = QRegularExpression(QStringLiteral("(?<=-)\\d{4}(?=-)")).match(input);
        if(!yearMatch.hasMatch())
            yearMatch = QRegularExpression(QStringLiteral("(?<=-)\\d{2,4}(?=-)")).match(input);
        if(!yearMatch.hasMatch())
            return nullptr;
        numericYear = yearMatch.captured(0).toInt();
    }

    if(numericYear < 100)
        numericYear += 1300;

    // AM/PM correction
    if(amPmEnum == 1){ // PM
        if(numericHour < 12) numericHour += 12;
    }
    else if(amPmEnum == 0){ // AM
        if(numericHour == 12) numericHour = 0;
    }

    return new PersianDateTime(numericYear, numericMonth, numericDay, numericHour, numericMinute, numericSecond, numericMillisecond);
}

bool PersianDateTime::tryParse(const QString &persianDateTimeInString, PersianDateTime **result, const QString &dateSeparatorPattern)
{
    if(persianDateTimeInString.isEmpty()){
        if(result) *result = nullptr;
        return false;
    }
    PersianDateTime *parsed = parse(persianDateTimeInString, dateSeparatorPattern);
    if(!parsed){
        if(result) *result = nullptr;
        return false;
    }
    if(result) *result = parsed;
    return true;
}

PersianDateTime* PersianDateTime::parse(int numericPersianDate)
{
    QString s = QString::number(numericPersianDate);
    if(s.length() != 8)
        return nullptr;
    int yearValue = numericPersianDate / 10000;
    int dayValue = numericPersianDate % 100;
    int monthValue = numericPersianDate / 100 % 100;
    return new PersianDateTime(yearValue, monthValue, dayValue);
}

bool PersianDateTime::tryParse(int numericPersianDate, PersianDateTime **result)
{
    PersianDateTime *parsed = parse(numericPersianDate);
    if(!parsed){
        if(result) *result = nullptr;
        return false;
    }
    if(result) *result = parsed;
    return true;
}

PersianDateTime* PersianDateTime::parseLong(qlonglong numericPersianDateTime)
{
    QString s = QString::number(numericPersianDateTime);
    if(s.length() != 17)
        return nullptr;
    int yearValue = int(numericPersianDateTime / 10000000000000LL);
    int monthValue = int(numericPersianDateTime / 100000000000LL % 100);
    int dayValue = int(numericPersianDateTime / 1000000000LL % 100);
    int hourValue = int(numericPersianDateTime / 10000000LL % 100);
    int minuteValue = int(numericPersianDateTime / 100000LL % 100);
    int secondValue = int(numericPersianDateTime / 1000LL % 100);
    int msValue = int(numericPersianDateTime % 1000);
    return new PersianDateTime(yearValue, monthValue, dayValue, hourValue, minuteValue, secondValue, msValue);
}

bool PersianDateTime::tryParseLong(qlonglong numericPersianDateTime, PersianDateTime **result)
{
    PersianDateTime *parsed = parseLong(numericPersianDateTime);
    if(!parsed){
        if(result) *result = nullptr;
        return false;
    }
    if(result) *result = parsed;
    return true;
}

// ---------- arithmetic ----------

PersianDateTime *PersianDateTime::clone(QDateTime newDateTime)
{
    PersianDateTime *copy = new PersianDateTime(newDateTime);
    copy->setPersianNumber(m_PersianNumber);
    return copy;
}

PersianDateTime* PersianDateTime::addMilliseconds(qlonglong milliseconds)
{
    return clone(m_DateTime.addMSecs(milliseconds));
}

PersianDateTime* PersianDateTime::addSeconds(qlonglong seconds)
{
    return clone(m_DateTime.addSecs(seconds));
}

PersianDateTime* PersianDateTime::addMinutes(int minutes)
{
    return clone(m_DateTime.addSecs(qlonglong(minutes) * 60));
}

PersianDateTime* PersianDateTime::addHours(int hours)
{
    return clone(m_DateTime.addSecs(qlonglong(hours) * 3600));
}

PersianDateTime* PersianDateTime::addDays(int days)
{
    return clone(m_DateTime.addDays(days));
}

PersianDateTime* PersianDateTime::addMonths(int months)
{
    QCalendar::YearMonthDay ymd = m_Calendar.partsFromDate(m_DateTime.date());
    int totalMonths = (ymd.year * 12 + (ymd.month - 1)) + months;
    int newYear = totalMonths / 12;
    int newMonth = totalMonths % 12 + 1;
    QDate firstOfNewMonth = m_Calendar.dateFromParts(newYear, newMonth, 1);
    int newDay = qMin(ymd.day, firstOfNewMonth.isValid() ? firstOfNewMonth.daysInMonth(m_Calendar) : ymd.day);
    QDate newDate = m_Calendar.dateFromParts(newYear, newMonth, newDay);
    return clone(QDateTime(newDate, m_DateTime.time()));
}

PersianDateTime* PersianDateTime::addYears(int years)
{
    QCalendar::YearMonthDay ymd = m_Calendar.partsFromDate(m_DateTime.date());
    int newYear = ymd.year + years;
    int newDay = qMin(ymd.day, m_Calendar.dateFromParts(newYear, ymd.month, 1).daysInMonth(m_Calendar));
    QDate newDate = m_Calendar.dateFromParts(newYear, ymd.month, newDay);
    return clone(QDateTime(newDate, m_DateTime.time()));
}

PersianDateTime* PersianDateTime::setTime(int hour, int minute, int second, int millisecond)
{
    QDateTime copy = m_DateTime;
    copy.setTime(QTime(hour, minute, second, millisecond));
    return clone(copy);
}

PersianDateTime* PersianDateTime::getFirstDayOfWeek()
{
    // Persian week starts Saturday (persianIndex 0)
    static const int persianIndexByQtDay[8] = {0, 2, 3, 4, 5, 6, 0, 1};
    int persianIndex = persianIndexByQtDay[dayOfWeek()];
    return addDays(-persianIndex);
}

PersianDateTime* PersianDateTime::getPersianWeekend()
{
    static const int persianIndexByQtDay[8] = {0, 2, 3, 4, 5, 6, 0, 1};
    int persianIndex = persianIndexByQtDay[dayOfWeek()];
    return addDays(6 - persianIndex);
}

PersianDateTime* PersianDateTime::getPersianDateOfLastDayOfMonth()
{
    return new PersianDateTime(year(), month(), getMonthDays());
}

PersianDateTime* PersianDateTime::getPersianDateOfLastDayOfYear()
{
    return new PersianDateTime(year(), 12, isLeapYear() ? 30 : 29);
}

qlonglong PersianDateTime::subtract(PersianDateTime *other)
{
    if(!other) return 0;
    return other->date().msecsTo(m_DateTime); // this - other, like C# Subtract
}

// ---------- differences ----------

int PersianDateTime::monthDifference(QDateTime dateTime)
{
    PersianDateTime other(dateTime);
    return qAbs(other.month() - month() + 12 * (other.year() - year()));
}

int PersianDateTime::differenceQuarter(QDateTime targetDateTime)
{
    PersianDateTime target(targetDateTime);
    int seasonIndex = year() * 4 + (month() - 1) / 3;
    int targetSeasonIndex = target.year() * 4 + (target.month() - 1) / 3;
    return qAbs(targetSeasonIndex - seasonIndex) + 1;
}

// ---------- Hijri ----------

QVariantMap PersianDateTime::toHijri(int hijriAdjustment)
{
    QCalendar hijri(QCalendar::System::IslamicCivil);
    QDateTime adjusted = m_DateTime.addDays(hijriAdjustmentToDate(hijriAdjustment));
    QCalendar::YearMonthDay ymd = hijri.partsFromDate(adjusted.date());

    static const QStringList monthNames = {
        QStringLiteral(""),
        QStringLiteral("محرم"), QStringLiteral("صفر"), QStringLiteral("ربیع الاول"),
        QStringLiteral("ربیع الثانی"), QStringLiteral("جمادی الاولی"), QStringLiteral("جمادی الاخره"),
        QStringLiteral("رجب"), QStringLiteral("شعبان"), QStringLiteral("رمضان"),
        QStringLiteral("شوال"), QStringLiteral("ذوالقعده"), QStringLiteral("ذوالحجه")
    };

    QVariantMap result;
    result[QStringLiteral("day")] = ymd.day;
    result[QStringLiteral("month")] = ymd.month;
    result[QStringLiteral("year")] = ymd.year;
    result[QStringLiteral("monthName")] = (ymd.month >= 1 && ymd.month <= 12) ? monthNames[ymd.month] : QString();
    return result;
}

QVariantList PersianDateTime::getStartDayOfRamadan(int hijriAdjustment)
{
    QVariantList result;
    QCalendar hijri = hijriCalendar(hijriAdjustment);

    PersianDateTime *firstOfYear = new PersianDateTime(year(), 1, 1);
    PersianDateTime *lastOfYear = getPersianDateOfLastDayOfYear();

    int firstHijriYear = hijri.partsFromDate(firstOfYear->date().date().addDays(hijriAdjustmentToDate(hijriAdjustment))).year;
    int lastHijriYear = hijri.partsFromDate(lastOfYear->date().date().addDays(hijriAdjustmentToDate(hijriAdjustment))).year;
    delete firstOfYear;
    delete lastOfYear;

    for(int hijriYear = firstHijriYear; hijriYear <= lastHijriYear; ++hijriYear)
    {
        QDate ramadanStart = hijri.dateFromParts(hijriYear, 9, 1);
        if(!ramadanStart.isValid()) continue;
        PersianDateTime startDayOfRamadan(QDateTime(ramadanStart.addDays(-hijriAdjustmentToDate(hijriAdjustment)), QTime(0,0)));
        if(startDayOfRamadan.year() == year())
        {
            QVariantMap entry;
            entry[QStringLiteral("year")] = startDayOfRamadan.year();
            entry[QStringLiteral("month")] = startDayOfRamadan.month();
            entry[QStringLiteral("day")] = startDayOfRamadan.day();
            result.append(entry);
        }
    }
    return result;
}
