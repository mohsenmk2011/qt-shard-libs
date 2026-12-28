#include "ordermanager.h"

OrderManager::OrderManager(QObject *parent): JooyaNetwork{parent}
{

}

void OrderManager::getList(QString userId,bool paid)
{
    setIsProcssing(true);
    QString url = QString("api2/Order/UnPaidList?userId=%1").arg(userId);
    if(paid)
    {
        url = QString("api2/Order/PaidList?userId=%1").arg(userId);
    }
    QNetworkReply* r=getRequest(url);
    setBeSilent(true);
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

OrderListModel *OrderManager::orders()
{
    return &m_orders;
}
