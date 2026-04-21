/**
 * @file ExistingAutomatonsListModel.h
 * @brief Defines the AutomatonListModel class, a QAbstractListModel for managing
 *        a list of automaton entries, typically for display in QML.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef AUTOMATONLISTMODEL_H
#define AUTOMATONLISTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QDebug>
#include "AutomatonModel.h" // Assumed to define the type 'AutomatonModel' used in m_automatons

/**
 * @class AutomatonListModel
 * @brief Provides a QAbstractListModel for managing and displaying a list of automaton entries.
 *
 * This model is designed to be used with QML views (like ListView) to display information
 * about multiple automatons, such as their names, file paths, and associated network ports.
 * It loads its data from a text file that tracks running automaton instances.
 * The `AutomatonModel` type stored in `m_automatons` is expected to provide data
 * accessible via the defined roles (NameRole, CompletePathRole, PortRole).
 */
class AutomatonListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    /**
     * @brief Defines the data roles for items in the AutomatonListModel.
     *
     * These roles are used by QML views to access specific pieces of data
     * for each automaton entry in the list.
     */
    enum Roles {
        NameRole = Qt::UserRole + 1, ///< Role for accessing the automaton's name.
        CompletePathRole,            ///< Role for accessing the full file path of the automaton.
        PortRole                     ///< Role for accessing the network port associated with the automaton.
    };

    /**
     * @brief Constructs an AutomatonListModel.
     * @param parent The parent QObject, if any.
     */
    explicit AutomatonListModel(QObject *parent = nullptr);

    /**
     * @brief Returns the number of automaton entries currently in the model.
     * This corresponds to the number of items in the `m_automatons` list.
     * @param parent The parent model index. Unused for QAbstractListModel as it's a flat list.
     * @return The total number of rows (automaton entries).
     */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    /**
     * @brief Retrieves the data for a specific item and role.
     *
     * This function is called by views to get the data to display. It accesses
     * the `AutomatonModel` object at the given `index` from the `m_automatons` list
     * and returns the appropriate piece of information based on the requested `role`.
     *
     * @param index The QModelIndex of the item whose data is requested. This index
     *              contains the row number corresponding to an entry in `m_automatons`.
     * @param role The data role (e.g., NameRole, CompletePathRole, PortRole) to retrieve.
     * @return A QVariant containing the requested data. If the index is invalid,
     *         the role is not supported, or data is not available, an invalid QVariant is returned.
     */
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    /**
     * @brief Provides a mapping from role integer values to their string names.
     * This is essential for QML to refer to roles by name (e.g., in a `Repeater` or `ListView`,
     * one might use `model.name` if "name" is the byte array associated with `NameRole`).
     * @return A QHash where keys are role enum values (e.g., `NameRole`) and values are their
     *         corresponding byte array names (e.g., `"name"`).
     */
    QHash<int, QByteArray> roleNames() const override;

public slots:
    /**
     * @brief Loads the list of automaton entries from a persistent source.
     *
     * This Q_INVOKABLE slot can be called from QML or other C++ code.
     * Despite the name "loadFromDatabase", this method currently reads data
     * from a text file that logs information about currently running automaton instances.
     * It populates or updates the `m_automatons` list and emits appropriate signals
     * (e.g., `beginInsertRows`, `endInsertRows`, or `dataChanged`) to notify views of changes.
     *
     * @return True if loading was successful (e.g., file found and parsed correctly), false otherwise.
     */
    Q_INVOKABLE bool loadFromDatabase();

private:
    /**
     * @brief Internal storage for the automaton entries.
     * Each `AutomatonModel` object in this list represents one item in the model.
     * The `AutomatonModel` type is expected to be defined in "AutomatonModel.h" and
     * should be copyable if stored by value in a QList. If `AutomatonModel` is a
     * QObject-derived class like `MooreAutomatonModel`, this list should typically
     * store pointers (e.g., `QList<AutomatonModel*>`) to avoid issues with QObject's
     * non-copyable nature and to manage object lifetime appropriately.
     */
    QList<AutomatonModel> m_automatons;
};

#endif // AUTOMATONLISTMODEL_H