#ifndef PERSIANDATEPICKERLISTMODEL_H
#define PERSIANDATEPICKERLISTMODEL_H

#include <QObject>
#include <QAbstractListModel>
#include <QVariantList>
#include <persianmonthitem.h>

///
/// \brief The PersianDatePickerListModel class
/// One row per Persian month, for the picker's SwipeView Repeater.
/// PersianDatePickerManager owns and populates it.
///
class PersianDatePickerListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        MonthItemRole = Qt::UserRole + 1,
        YearRole,
        MonthRole,
        MonthNameRole
    };
    Q_ENUM(Roles)

    explicit PersianDatePickerListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;

    void setMonths(const QList<PersianMonthItem *> &months);

signals:
    void countChanged();

private:
    QList<PersianMonthItem *> m_Months;
};

#endif // PERSIANDATEPICKERLISTMODEL_H
