#include "ordermanager.h"

OrderManager::OrderManager(QObject *parent): JooyaNetwork{parent}
{

}

void OrderManager::getList(QString userId)
{
    setIsProcssing(true);
    QString url = QString("api2/Order/PaidList?userId=%1").arg(userId);
    QNetworkReply* r=getRequest(url);
    connect(r,SIGNAL(finished()),this,SLOT(onGetList()));
}

void OrderManager::onGetList()
{
    QNetworkReply* reply=convertToReply(sender());
    qDebug()<<"get order list finished";
    if(reply->error()==QNetworkReply::NoError)
    {
        m_orders.removeRows();
        QJsonArray array=jsonUtility()->convertToJsonArray(reply->readAll());
        qDebug()<<"order count() => "<<array.count();
        for (int i = 0; i < array.count(); ++i) {
            Order* e=new Order();
            e->fromJson(jsonUtility()->convertToJsonObject(array.at(i)));
            m_orders.addOrUpdate(e);
        }
    }
    else
    {
        emit basketIsEmpty();
        showMessage(reply);
    }
}

void OrderManager::getBasket(QString userId)
{
    setIsProcssing(true);
    QString url = QString("api2/Order/Current?userId=%1&isWeb=false").arg(userId);
    QNetworkReply* r=getRequest(url);
    setBeSilent(true);
    connect(r,SIGNAL(finished()),this,SLOT(onGetBasket()));
}

void OrderManager::onGetBasket()
{
    QNetworkReply* reply=convertToReply(sender());
    qDebug()<<"get basket finished";
    if(reply->error()==QNetworkReply::NoError)
    {
        QJsonObject obj=jsonUtility()->convertToJsonObject(reply->readAll());
        Order* e=new Order();
        e->fromJson(obj);
        m_orders.addOrUpdate(e);
    }
    else
    {
        emit basketIsEmpty();
        showMessage(reply);
    }
}

OrderListModel *OrderManager::orders()
{
    return &m_orders;
}
