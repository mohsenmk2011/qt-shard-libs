#include "orderlistmodel.h"

OrderListModel::OrderListModel(QObject *parent): QAbstractListModel{parent}
{
    m_List = {};
}

QHash<int, QByteArray> OrderListModel::roleNames() const
{
    QHash<int,QByteArray> roles;
    roles[OrderRole]="model";
    return roles;
}

QVariant OrderListModel::data(const QModelIndex &index, int role) const
{
    int i=index.row();
    if(i<0||i>=m_List.size())
    {
        return QVariant(QVariant::Invalid);
    }
    else if(i==m_List.count()-1){
        emit scrolledToEnd();
    }

    Order *entity =m_List[i];
    if(role==OrderRole){
        return QVariant::fromValue(entity);
    }
    else {
        return QVariant();
    }
}

int OrderListModel::rowCount(const QModelIndex &parent) const
{
    return m_List.count();
}

bool OrderListModel::removeRows(int row, int count, const QModelIndex &parent)
{
    int c=rowCount();
    if(c<=0){
        return  true;
    }
    beginRemoveRows(QModelIndex(),0,c-1);
    for (int i = 0; i <c&&rowCount()>0 ; ++i) {
        m_List.removeAt(0);
    }
    endRemoveRows();
    return true;
}
Order* OrderListModel::get(int index)
{
    if(m_List.count()>0){
        if(index>=0&&index<m_List.count()){
            return  m_List.at(index);
        }
    }
    return  nullptr;
}

void OrderListModel::addOrUpdate(Order *u)
{
    bool exists=false;
    for (int i = 0; i < m_List.count(); ++i) {
        if(m_List[i]->id()==u->id())
        {
            m_List[i]=u;
            exists=true;
            QModelIndex mi=createIndex(i,i);
            emit dataChanged(mi,mi);
        }
    }
    if(!exists)
    {
        beginInsertRows(QModelIndex(),rowCount(),rowCount());
        m_List<< u;
        endInsertRows();
    }
    connect(u,SIGNAL(deleteSucceed()),this,SLOT(deleteItem()));
}

bool OrderListModel::deleteItem()
{
    if(rowCount()<=0){
        return  true;
    }
    int id=qobject_cast<Order*>(sender())->id();

    for (int i = 0; i <rowCount()&&rowCount()>0 ; ++i) {
        if(m_List.at(i)->id()==id){
            beginRemoveRows(QModelIndex(),i,i);
            m_List.removeAt(i);
            endRemoveRows();
            return true;
        }
    }
}
