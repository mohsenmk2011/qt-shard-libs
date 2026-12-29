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
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectedDateChanged)

    /// Index of the current (today's) month inside the list model,
    /// so the picker's SwipeView can open on the current month.
    Q_PROPERTY(int currentMonthIndex READ currentMonthIndex NOTIFY monthCountChanged)


    /// below properties is just helper for editing time of selectedDate from qml(PersianDateTimePickerDialog)
    Q_PROPERTY(int hour READ hour WRITE setHour NOTIFY hourChanged FINAL)
    Q_PROPERTY(int minute READ minute WRITE setMinute NOTIFY minuteChanged FINAL)

public:
    explicit PersianDatePickerManager(QObject *parent = nullptr);
    ~PersianDatePickerManager() override;

    PersianDatePickerListModel *listModel() const;
    int monthCount() const;
    void setMonthCount(int count);
    int currentMonthIndex() const;
    QDateTime selectedDate() const;
    bool hasSelection() const;


    int hour() const;
    void setHour(int newHour);
    int minute() const;
    void setMinute(int newMinue);

    Q_INVOKABLE void selectDay(int persianYear, int persianMonth, int persianDay);
    Q_INVOKABLE void reset();

signals:
    void monthCountChanged();
    void selectedDateChanged();

    void hourChanged();
    void minuteChanged();
private:
    void rebuildMonths();

    PersianDatePickerListModel *m_ListModel;
    QList<PersianMonthItem *> m_Months;
    int m_MonthCount;
    int m_CurrentMonthIndex;
    QDateTime m_SelectedDate;

    int m_hour;
    int m_minute;
    bool m_timeEdited;
};

#endif // PERSIANDATEPICKERMANAGER_H
