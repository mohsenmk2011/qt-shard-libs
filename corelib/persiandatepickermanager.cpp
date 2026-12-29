#include "persiandatepickermanager.h"

PersianDatePickerManager::PersianDatePickerManager(QObject *parent)
    : QObject(parent)
    , m_ListModel(new PersianDatePickerListModel(this))
    , m_MonthCount(12)
    , m_CurrentMonthIndex(6)
    , m_hour(0)
    , m_minute(0)
    , m_timeEdited(false)
{
    rebuildMonths();
}

PersianDatePickerManager::~PersianDatePickerManager()
{
    qDeleteAll(m_Months);
}

PersianDatePickerListModel *PersianDatePickerManager::listModel() const
{
    return m_ListModel;
}

int PersianDatePickerManager::monthCount() const
{
    return m_MonthCount;
}

int PersianDatePickerManager::currentMonthIndex() const
{
    return m_CurrentMonthIndex;
}

void PersianDatePickerManager::setMonthCount(int count)
{
    if (count < 1 || count == m_MonthCount)
        return;

    m_MonthCount = count;
    rebuildMonths();
    emit monthCountChanged();
}

QDateTime PersianDatePickerManager::selectedDate() const
{
    return m_SelectedDate;
}

bool PersianDatePickerManager::hasSelection() const
{
    return m_SelectedDate.isValid();
}

//======================= helper properties =====================
int PersianDatePickerManager::hour() const
{
    return m_hour;
}

void PersianDatePickerManager::setHour(int newHour)
{
    if (m_hour == newHour)
        return;
    m_hour = newHour;
    m_timeEdited = true;
    emit hourChanged();
    if (!m_SelectedDate.isValid())
        return;
    QTime t = m_SelectedDate.time();
    t = QTime(newHour,t.minute(),0);
    m_SelectedDate.setTime(t);
    emit selectedDateChanged();
}

int PersianDatePickerManager::minute() const
{
    return m_minute;
}

void PersianDatePickerManager::setMinute(int newMinue)
{
    if (m_minute == newMinue)
        return;
    m_minute = newMinue;
    m_timeEdited = true;
    emit minuteChanged();
    if (!m_SelectedDate.isValid())
        return;
    QTime t = m_SelectedDate.time();
    t = QTime(t.hour(),newMinue,0);
    m_SelectedDate.setTime(t);
    emit selectedDateChanged();
}

//======================= methods =====================

void PersianDatePickerManager::selectDay(int persianYear, int persianMonth, int persianDay)
{
    // PersianDateTime does the Jalali -> Gregorian conversion; we only keep the QDateTime.
    QDateTime newDate = PersianDateTime(persianYear, persianMonth, persianDay).date();
    // Keep the time the user picked in TimePicker; otherwise default to now.
    const QTime t = m_timeEdited
            ? QTime(m_hour, m_minute, 0)
            : QDateTime::currentDateTime().time();
    newDate.setTime(t);

    if (newDate == m_SelectedDate)
        return;

    m_SelectedDate = newDate;
    emit selectedDateChanged();
    m_hour = t.hour();
    m_minute = t.minute();
    emit minuteChanged();
    emit hourChanged();
}

void PersianDatePickerManager::reset()
{
    m_timeEdited = false;
    if (m_SelectedDate.isValid()) {
        m_SelectedDate = QDateTime();
        emit selectedDateChanged();
    }
}

void PersianDatePickerManager::rebuildMonths()
{
    // Window of months around today: 6 before the current month, then
    // monthCount - 7 after it (so with the default 12, that's 6 before,
    // current, 5 after).
    // The current month always lands at index 6 unless monthCount was
    // shrunk below 7; clamp so the picker never points past the last page.
    PersianDateTime *today = PersianDateTime::now();
    int monthsBack = 6;
    m_CurrentMonthIndex = qBound(0, monthsBack, m_MonthCount - 1);

    // Anchor: month that is (monthsBack) months before the current month.
    int anchorYear = today->year();
    int anchorMonth = today->month() - monthsBack;
    while (anchorMonth < 1) {
        anchorMonth += 12;
        --anchorYear;
    }
    today->deleteLater();

    QList<PersianMonthItem *> months;
    months.reserve(m_MonthCount);

    int year = anchorYear;
    int month = anchorMonth;
    for (int i = 0; i < m_MonthCount; ++i) {
        months.append(new PersianMonthItem(year, month, this));
        ++month;
        if (month > 12) {
            month = 1;
            ++year;
        }
    }

    qDeleteAll(m_Months);
    m_Months = months;
    m_ListModel->setMonths(m_Months);
}
