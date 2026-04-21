/**
 * @file NetworkController.h
 * @brief Defines the NetworkController and MessageReceiver classes for managing
 *        network communication with automaton processes.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef NETWORKCONTROLLER_H
#define NETWORKCONTROLLER_H

#include "communicationManager.h" // Assumed to define GUICommunicationManager
#include <QObject> // Changed from <qobject.h> to preferred Qt5/6 style
#include <QTimer>  // Changed from <qtimer.h>
#include <QThread>

// Forward declaration for MessageReceiver used within NetworkController
class MessageReceiver;

/**
 * @class NetworkController
 * @brief Manages network communication with an external automaton process.
 *
 * This class serves as a high-level interface for establishing connections,
 * sending messages to, and receiving messages from an automaton process.
 * It utilizes a `GUICommunicationManager` (from the Shared library) for the
 * underlying communication protocol and employs a `MessageReceiver` running
 * in a separate thread for asynchronous message handling.
 * It is designed to be used within a Qt application, particularly with QML,
 * exposing functionality via Q_INVOKABLE methods and Q_PROPERTY.
 */
class NetworkController : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a NetworkController object.
     * @param parent The parent QObject, if any, for Qt's object ownership system.
     */
    NetworkController(QObject* parent = nullptr);

    /**
     * @brief Destructor for NetworkController.
     *        Ensures proper cleanup of resources, including the receiver thread.
     */
    ~NetworkController();

    /**
     * @brief Attempts to establish a connection to an automaton process.
     * This method can be invoked from QML.
     * @param port The network port number on which the automaton process is listening.
     * @return True if the connection attempt was successful (or initiated successfully,
     *         depending on implementation), false otherwise.
     */
    Q_INVOKABLE bool connectToAutomaton(int port);

    /**
     * @brief Sends a message (QString) to the currently connected automaton process.
     * This method can be invoked from QML.
     * @param message The string message to be sent.
     * @return True if the message was successfully sent (or queued for sending),
     *         false if not connected or if an error occurred during sending.
     */
    Q_INVOKABLE bool sendMessage(const QString& message);

    /**
     * @brief Starts the asynchronous message listening process.
     * This typically involves starting the `MessageReceiver` in its dedicated thread.
     * This method can be invoked from QML.
     */
    Q_INVOKABLE void startListening();

    /**
     * @brief Stops the asynchronous message listening process.
     * This typically involves signaling the `MessageReceiver` to stop and waiting
     * for its thread to finish.
     * This method can be invoked from QML.
     */
    Q_INVOKABLE void stopListening();

    /**
     * @brief Q_PROPERTY providing the current connection status. (Read-only, Notifies on change)
     * True if a connection to an automaton is active, false otherwise.
     */
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY connectionStatusChanged)

    /**
     * @brief Gets the current connection status.
     * @return True if connected to an automaton, false otherwise.
     */
    bool isConnected() const { return m_isConnected; }

    /**
     * @brief Sends a message (std::string) to the connected automaton.
     * This is a C++ interface, potentially used internally or by other C++ components.
     * @param message The `std::string` message to send.
     * @return True if the message was successfully sent, false otherwise.
     */
    bool SendMessage(std::string message);

    /**
     * @brief Receives a message from the automaton (synchronously, if underlying manager supports it).
     * @note Depending on the `GUICommunicationManager` implementation, this might be blocking
     *       or might retrieve a message from a queue. Asynchronous reception is typically
     *       handled by `MessageReceiver`.
     * @return The received message as a `std::string`.
     */
    std::string ReceiveMessage();

    /**
     * @brief Establishes a connection to the specified automaton process port.
     * This is a C++ interface, likely a wrapper around the `GUICommunicationManager`'s connect method.
     * @param AutomatonProcessPort The port number to connect to.
     * @return True if the connection was successful, false otherwise.
     */
    bool Connect(int AutomatonProcessPort);

    // Public members for direct access or internal use by related classes (like MessageReceiver)
    // Consider making these private/protected if they aren't meant for general public access.
    QThread* m_receiverThread;         ///< Pointer to the QThread that runs the MessageReceiver.
    MessageReceiver* m_receiver;       ///< Pointer to the MessageReceiver instance.
    bool m_isConnected;                ///< Flag indicating the current connection status.

    /**
     * @brief Instance of the communication manager from the shared library.
     * This object handles the low-level details of network communication.
     */
    GUICommunicationManager automatonCommunicationManager;

signals:
    /**
     * @brief Emitted when a new message is received from the connected automaton.
     * @param message The content of the received message as a QString.
     */
    void messageReceived(const QString& message);

    /**
     * @brief Emitted when the connection status to the automaton changes
     *        (e.g., after a successful connection or a disconnection).
     */
    void connectionStatusChanged();

    /**
     * @brief Emitted when a network-related error occurs.
     * @param error A QString describing the error.
     */
    void errorOccurred(const QString& error);

private slots:
    /**
     * @brief Private slot to handle messages received from the `MessageReceiver`.
     * This slot is connected to the `MessageReceiver::messageReceived` signal
     * and re-emits the `NetworkController::messageReceived` signal.
     * @param message The message received from the `MessageReceiver`.
     */
    void onPrivateMessageReceived(const QString& message);

    /**
     * @brief Private slot to handle errors reported by the `MessageReceiver`.
     * This slot is connected to the `MessageReceiver::error` signal
     * and re-emits the `NetworkController::errorOccurred` signal.
     * @param errorMsg The error message from the `MessageReceiver`.
     */
    void onPrivateErrorOccurred(const QString& errorMsg);
};

/**
 * @class MessageReceiver
 * @brief Handles asynchronous message reception in a separate thread.
 *
 * This class is designed to be moved to a dedicated `QThread`. Its `startReceiving`
 * slot typically enters a loop where it continuously attempts to receive messages
 * using the `NetworkController`'s communication manager. When a message is received
 * or an error occurs, it emits corresponding signals.
 */
class MessageReceiver : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructs a MessageReceiver object.
     * @param controller A pointer to the `NetworkController` instance that owns this receiver.
     *                   This allows the receiver to access the communication manager.
     */
    MessageReceiver(NetworkController* controller);

    // Public members - consider encapsulation if not strictly needed as public
    NetworkController* m_controller; ///< Pointer to the parent NetworkController.
    bool m_running;                  ///< Flag to control the receiving loop's execution.

public slots:
    /**
     * @brief Slot to begin the message receiving loop.
     * This method is typically called when the thread it resides in is started.
     * It sets `m_running` to true and enters a loop that polls for messages.
     */
    void startReceiving();

    /**
     * @brief Slot to stop the message receiving loop.
     * This method sets `m_running` to false, causing the receiving loop in `startReceiving`
     * to terminate.
     */
    void stopReceiving();

signals:
    /**
     * @brief Emitted when a message is successfully received from the network.
     * @param message The content of the received message as a QString.
     */
    void messageReceived(const QString& message);

    /**
     * @brief Emitted when an error occurs during the message reception process.
     * @param errorMsg A QString describing the error.
     */
    void error(const QString& errorMsg);
};

#endif // NETWORKCONTROLLER_H