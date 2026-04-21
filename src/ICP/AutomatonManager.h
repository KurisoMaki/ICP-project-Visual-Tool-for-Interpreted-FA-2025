/**
 * @file AutomatonManager.h
 * @brief Defines the AutomatonManager class, responsible for managing Moore automaton models,
 *        including their lifecycle (loading, saving, running) and interaction with network components.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef AUTOMATONMANAGER_H
#define AUTOMATONMANAGER_H

#include <QObject>
#include <QString>
#include "AutomatModel.h" // For MooreAutomatonModel and potentially MooreAutomaton via automat.h

// Forward declaration to avoid circular dependency if NetworkController includes AutomatonManager.h
class NetworkController;

/**
 * @class AutomatonManager
 * @brief Manages operations related to Moore automaton models.
 *
 * This class acts as a central controller for handling Moore automatons. It facilitates
 * loading models from files, saving them, converting between the core C++ representation
 * (`MooreAutomaton`) and the QML-friendly `MooreAutomatonModel`, and managing the
 * execution state of an automaton, potentially involving network communication via a
 * `NetworkController`.
 */
class AutomatonManager : public QObject
{
    Q_OBJECT
    /** @brief The file path associated with the current automaton model, used for saving and loading. (Read-Write, Notifies on change) */
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    /** @brief Indicates whether the automaton managed by this manager is currently running. (Read-Write, Notifies on change) */
    Q_PROPERTY(bool isRunning READ isRunning WRITE setIsRunning NOTIFY isRunningChanged)
    /** @brief The network port number used for communication related to the automaton (e.g., for remote control or status). (Read-Write, Notifies on change) */
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY portChanged)
    /** @brief A pointer to the currently active `MooreAutomatonModel`. (Read-Write, Notifies on change) */
    Q_PROPERTY(MooreAutomatonModel* currentModel READ currentModel WRITE setCurrentModel NOTIFY currentModelChanged)

public:
    /**
     * @brief Sets the network controller to be used by this manager.
     * @param controller A pointer to the `NetworkController` instance.
     */
    void setNetworkController(NetworkController* controller);

    /**
     * @brief Constructs an AutomatonManager object.
     * @param parent The parent QObject, if any.
     */
    explicit AutomatonManager(QObject *parent = nullptr);

    /**
     * @brief Destructor for AutomatonManager.
     *        Manages cleanup of resources, particularly the `m_currentModel` if owned.
     */
    ~AutomatonManager();

    /**
     * @brief Gets the current file path for automaton operations.
     * @return The file path as a QString.
     */
    QString path() const;

    /**
     * @brief Sets the file path for automaton operations.
     * Emits pathChanged() if the new path is different.
     * @param path The new file path.
     */
    void setPath(const QString &path);

    /**
     * @brief Gets the network port number.
     * @return The port number as an integer.
     */
    int port() const;

    /**
     * @brief Sets the network port number.
     * Emits portChanged() if the new port is different.
     * @param port The new port number.
     */
    void setPort(int port);

    /**
     * @brief Checks if the automaton is currently considered to be running.
     * @return True if the automaton is running, false otherwise.
     */
    bool isRunning() const;

    /**
     * @brief Sets the running state of the automaton.
     * Emits isRunningChanged() if the new state is different.
     * @param running The new running state (true for running, false for not running).
     */
    void setIsRunning(bool running);

    /**
     * @brief Loads a `MooreAutomatonModel` from the file specified by the current `path()`.
     * This method can be invoked from QML.
     * @return A pointer to the loaded `MooreAutomatonModel`. The caller may need to manage its lifecycle
     *         or it might be set as the `currentModel`. Ownership semantics should be clear from implementation.
     *         Returns nullptr on failure.
     */
    Q_INVOKABLE MooreAutomatonModel* getModelFromFile();

    /**
     * @brief Saves the `currentModel()` to the file specified by the current `path()`.
     * This method can be invoked from QML.
     * @return True if the model was saved successfully, false otherwise.
     */
    Q_INVOKABLE bool saveModelToFile();

    /**
     * @brief Converts a core `MooreAutomaton` object to a QML-friendly `MooreAutomatonModel`.
     * @param automaton The source `MooreAutomaton` object (from the shared library).
     * @return A pointer to a new `MooreAutomatonModel` instance. The caller is responsible for the memory management
     *         of the returned object.
     */
    MooreAutomatonModel* convertSharedToGUI(MooreAutomaton automaton);

    /**
     * @brief Converts a QML-friendly `MooreAutomatonModel` to a core `MooreAutomaton` object.
     * @param automaton The source `MooreAutomatonModel` object.
     * @return A pointer to a new `MooreAutomaton` instance (from the shared library). The caller is responsible
     *         for the memory management of the returned object.
     */
    MooreAutomaton* convertGUIToShared(const MooreAutomatonModel* automaton);

    /**
     * @brief Initializes the `currentModel` with a new, empty `MooreAutomatonModel`.
     * Any existing `currentModel` is typically deleted.
     * This method can be invoked from QML.
     */
    Q_INVOKABLE void InitCurrentModelEmpty();

    /**
     * @brief Gets a pointer to the currently active `MooreAutomatonModel`.
     * @return A pointer to the current `MooreAutomatonModel`.
     */
    MooreAutomatonModel* currentModel() const { return m_currentModel; }

    /**
     * @brief Sets the currently active `MooreAutomatonModel`.
     * Emits currentModelChanged(). The manager might take ownership or simply store the pointer,
     * depending on its design.
     * @param model A pointer to the `MooreAutomatonModel` to be set as current.
     */
    void setCurrentModel(MooreAutomatonModel* model) {
        if (m_currentModel != model) { // Prevent self-assignment and redundant signals
            // Consider ownership: if m_currentModel was owned and is being replaced, delete it here.
            // delete m_currentModel; // If AutomatonManager owns the model.
            m_currentModel = model;
            emit currentModelChanged();
        }
    }

    /**
     * @brief Initiates the execution of the `currentModel()`.
     * The specifics of "running" (e.g., starting a simulation, deploying to a server)
     * depend on the implementation, potentially involving the `NetworkController`.
     * This method can be invoked from QML.
     * @return An integer status code; 0 typically indicates success, non-zero indicates an error.
     */
    Q_INVOKABLE int run();

    /**
     * @brief Requests to send a shutdown signal to a running automaton instance identified by port.
     * This likely involves network communication via the `NetworkController`.
     * This method can be invoked from QML.
     * @param port The port number of the automaton instance to shut down.
     * @return True if the shutdown request was successfully sent, false otherwise.
     */
    Q_INVOKABLE bool requestSendShutdownSignal(int port);

    /**
     * @brief Requests the removal of an entry (e.g., a record of a running instance) from a persistent store or file.
     * This might be used to clean up registry entries for automaton instances.
     * This method can be invoked from QML.
     * @param port The port number identifying the entry to remove.
     * @return True if the removal request was successful, false otherwise.
     */
    Q_INVOKABLE bool requestRemoveEntryFromFile(int port);

signals:
    /**
     * @brief Emitted when the file path (`m_path`) changes.
     */
    void pathChanged();

    /**
     * @brief Emitted when the running state (`m_isRunning`) of the automaton changes.
     */
    void isRunningChanged();

    /**
     * @brief Emitted when the network port number (`m_port`) changes.
     */
    void portChanged();

    /**
     * @brief Emitted when the `currentModel` pointer changes to a new `MooreAutomatonModel`.
     */
    void currentModelChanged();

private:
    QString m_path;                             ///< Stores the file path for loading/saving the automaton model.
    bool m_isRunning;                           ///< Flag indicating if the automaton is currently active/running.
    int m_port;                                 ///< Network port associated with the automaton for communication.
    MooreAutomatonModel* m_currentModel = nullptr; ///< Pointer to the currently managed Moore automaton model. Ownership might be handled by this class.
    NetworkController* m_mainNetworkController = nullptr; ///< Pointer to the network controller for handling network-related operations.
};

#endif // AUTOMATONMANAGER_H