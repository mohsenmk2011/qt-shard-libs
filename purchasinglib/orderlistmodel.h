#ifndef ORDERLISTMODEL_H
#define ORDERLISTMODEL_H

#include <QObject>
#include<order.h>
#include<QAbstractListModel>

class OrderListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit OrderListModel(QObject *parent = nullptr);
    enum OrderRoles {
        OrderRole=Qt::UserRole+1
    };

    QHash<int,QByteArray> roleNames() const;
    QVariant data(const QModelIndex &index,int role) const;
    int rowCount(const QModelIndex &parent=QModelIndex()) const;

    bool removeRows(int row=0, int count=0, const QModelIndex &parent=QModelIndex());

    void addOrUpdate(Order* u);
    Order *get(int index);
signals:
    void scrolledToEnd() const;

private slots:
    bool deleteItem();
private:
    QList<Order*> m_List;
};

#endif // ORDERLISTMODEL_H
