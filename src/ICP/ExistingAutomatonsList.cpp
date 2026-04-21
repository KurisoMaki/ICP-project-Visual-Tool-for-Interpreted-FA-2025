/**
 * @file ExistingAutomatonsList.cpp
 * @brief Implements the AutomatonListModel class for managing a list of existing automatons.   
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "ExistingAutomatonsList.h"
#include "AutomatonModel.h"

AutomatonListModel::AutomatonListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int AutomatonListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_automatons.size();
}

QVariant AutomatonListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_automatons.size())
        return QVariant();

    const AutomatonModel &automaton = m_automatons[index.row()];

    switch (role) {
    case NameRole:
        return QString::fromStdString(automaton.name);
    case CompletePathRole:
        return QString::fromStdString(automaton.completePath);
    case PortRole:
        return automaton.port;
    case Qt::DisplayRole:
        return QString::fromStdString(automaton.name);
    default:
        return QVariant();
    }
    return QVariant();
}

QHash<int, QByteArray> AutomatonListModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[CompletePathRole] = "completePath";
    roles[PortRole] = "port";
    return roles;
}

bool AutomatonListModel::loadFromDatabase()
{
    beginResetModel();
    m_automatons.clear();
    AutomatonListFacade facade = AutomatonListFacade();
    auto models = facade.GetAllRunnignAutomatons();

    for(AutomatonModel model : models)
    {
        qDebug() <<"Model loaded " << QString::fromStdString(model.completePath);
        m_automatons.append(model);
    }

    endResetModel();
    return true;
}
