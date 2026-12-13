#include "persiandatepickermanager.h"

PersianDatePickerManager::PersianDatePickerManager(QObject *parent)
    : QObject(parent)
    , m_ListModel(new PersianDatePickerListModel(this))
    , m_MonthCount(12)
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

void PersianDatePickerManager::selectDay(int persianYear, int persianMonth, int persianDay)
{
    // PersianDateTime does the Jalali -> Gregorian conversion; we only keep the QDateTime.
    PersianDateTime selected(persianYear, persianMonth, persianDay);
    QDateTime newDate = selected.date();

    if (newDate == m_SelectedDate)
        return;

    m_SelectedDate = newDate;
    emit selectedDateChanged();
}

void PersianDatePickerManager::reset()
{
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
    PersianDateTime *today = PersianDateTime::now();
    int monthsBack = 6;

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
