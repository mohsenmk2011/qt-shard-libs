#ifndef PERSIANDATEPICKERMANAGER_H
#define PERSIANDATEPICKERMANAGER_H

#include <QObject>
#include <QDateTime>
#include <persiandatepickerlistmodel.h>
#include <persianmonthitem.h>

///
/// \brief The PersianDatePickerManager class
/// Controller for the multi-month Persian date picker.
/// Owns the list of months shown by the picker's SwipeView and turns
/// a tapped day into a QDateTime via PersianDateTime (no JS involved).
///
class PersianDatePickerManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(PersianDatePickerListModel* listModel READ listModel CONSTANT)
    Q_PROPERTY(int monthCount READ monthCount WRITE setMonthCount NOTIFY monthCountChanged)
    Q_PROPERTY(QDateTime selectedDate READ selectedDate NOTIFY selectedDateChanged)

public:
    explicit PersianDatePickerManager(QObject *parent = nullptr);
    ~PersianDatePickerManager() override;

    PersianDatePickerListModel *listModel() const;
    int monthCount() const;
    void setMonthCount(int count);
    QDateTime selectedDate() const;

    Q_INVOKABLE void selectDay(int persianYear, int persianMonth, int persianDay);
    Q_INVOKABLE void reset();

signals:
    void monthCountChanged();
    void selectedDateChanged();

private:
    void rebuildMonths();

    PersianDatePickerListModel *m_ListModel;
    QList<PersianMonthItem *> m_Months;
    int m_MonthCount;
    QDateTime m_SelectedDate;
};

#endif // PERSIANDATEPICKERMANAGER_H
