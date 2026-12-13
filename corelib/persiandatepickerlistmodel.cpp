#include "persiandatepickerlistmodel.h"

PersianDatePickerListModel::PersianDatePickerListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PersianDatePickerListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_Months.size();
}

QVariant PersianDatePickerListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_Months.size())
        return QVariant();

    PersianMonthItem *monthItem = m_Months.at(index.row());

    switch (role) {
    case MonthItemRole:
        return QVariant::fromValue(monthItem);
    case YearRole:
        return monthItem->year();
    case MonthRole:
        return monthItem->month();
    case MonthNameRole:
        return monthItem->monthName();
    default:
        return QVariant();
    }
}

QHash<int, QByteArray> PersianDatePickerListModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[MonthItemRole] = "monthItem";
    roles[YearRole] = "year";
    roles[MonthRole] = "month";
    roles[MonthNameRole] = "monthName";
    return roles;
}

int PersianDatePickerListModel::count() const
{
    return m_Months.size();
}

void PersianDatePickerListModel::setMonths(const QList<PersianMonthItem *> &months)
{
    beginResetModel();
    // Months are owned by the manager, so the model does not delete them here.
    m_Months = months;
    endResetModel();
    emit countChanged();
}
