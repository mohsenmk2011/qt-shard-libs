#ifndef ORDERMANAGER_H
#define ORDERMANAGER_H

#include <QObject>
#include<jooyanetwork.h>
#include<order.h>
#include<orderlistmodel.h>

class OrderManager : public JooyaNetwork
{
    Q_OBJECT
    Q_PROPERTY(OrderListModel* orders READ orders CONSTANT)
public:
    explicit OrderManager(QObject *parent = nullptr);

    Q_INVOKABLE void getList(QString userId);
    Q_INVOKABLE void getBasket(QString userId);

    OrderListModel *orders();
signals:
    void basketIsEmpty();
    void getOrderListFinished(bool isSucceed);

private slots:
    void onGetList();
    void onGetBasket();

private:
    OrderListModel m_orders;
};

#endif // ORDERMANAGER_H
