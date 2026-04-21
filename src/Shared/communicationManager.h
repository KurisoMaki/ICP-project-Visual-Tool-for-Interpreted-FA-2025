/**
 * @file communicationManager.h
 * @brief Header file for the base CommunicationManager class and its derived classes,
 *        AutomatonCommunicationManager and GUICommunicationManager, which handle
 *        network communication for automaton processes and GUI clients respectively.
 *        Provides platform-agnostic socket communication wrappers.
 * @author Sofiia Kucherenko (xkucer0v)
 */

#ifndef COMMUNICATIONMANAGER_H
#define COMMUNICATIONMANAGER_H

#include <string>
#include <vector>
#include <map>       // For message parsing/formatting (encode/decodeMessage)
#include <stdexcept> // For std::runtime_error (base for CommunicationException)

// Platform-specific includes and definitions for socket programming
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "Ws2_32.lib") // Link with Winsock library for MSVC
    using socklen_t = int;             // Define socklen_t for Windows if not already defined
#else // POSIX (Linux, macOS, etc.)
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>     // For close()
    #include <errno.h>      // For errno
    #include <fcntl.h>      // For fcntl (used in setNonBlocking)
    using SOCKET = int;     // Define SOCKET type for cross-platform compatibility with Windows-style code
    const int INVALID_SOCKET = -1; // Define INVALID_SOCKET for POSIX
    const int SOCKET_ERROR = -1;   // Define SOCKET_ERROR for POSIX
    #define closesocket close      // Map closesocket to POSIX close
    #define WSAGetLastError() errno // Map WSAGetLastError to POSIX errno
    #define WSAEWOULDBLOCK EWOULDBLOCK // Map Windows non-blocking error to POSIX equivalent
#endif

/**
 * @class CommunicationException
 * @brief Custom exception class for errors occurring during network communication.
 *
 * Inherits from `std::runtime_error` to provide a standard way of reporting
 * communication-related issues.
 */
class CommunicationException : public std::runtime_error {
public:
    /**
     * @brief Constructs a CommunicationException object.
     * @param message A descriptive message explaining the error.
     */
    CommunicationException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @class CommunicationManager
 * @brief Base class providing common functionalities for network communication.
 *
 * This class offers static methods for message encoding/decoding and protected
 * helper functions for socket initialization and management (like setting non-blocking mode).
 * It serves as a foundation for more specialized communication managers.
 */
class CommunicationManager {
public:
    /**
     * @brief Virtual destructor to ensure proper cleanup in derived classes.
     */
    virtual ~CommunicationManager() = default;

    /**
     * @brief Encodes a map of key-value string pairs into a single string message.
     * The specific encoding format (e.g., "key1:value1;key2:value2;") is an
     * implementation detail of this method.
     * @param data A map where keys and values are strings, representing the data to encode.
     * @return A single string representing the encoded message.
     */
    static std::string encodeMessage(const std::map<std::string, std::string>& data);

    /**
     * @brief Decodes a string message back into a map of key-value string pairs.
     * This method should be compatible with the format used by `encodeMessage`.
     * @param message The string message to decode.
     * @return A map of string key-value pairs extracted from the message.
     * @throws CommunicationException or other std::exception if decoding fails.
     */
    static std::map<std::string, std::string> decodeMessage(const std::string& message);

protected:
    SOCKET sockfd = INVALID_SOCKET; ///< The socket file descriptor. Initialized to an invalid state.
    bool initialized = false;       ///< Flag indicating whether the underlying socket system (e.g., Winsock) has been initialized.

    // DECLARATIONS ONLY (definitions are expected in a .cpp file):

    /**
     * @brief Initializes the socket library (e.g., Winsock on Windows).
     * This must be called before any socket operations on Windows.
     * On POSIX systems, this might be a no-op or perform minimal setup.
     * @return True if initialization was successful or not needed, false on error.
     */
    bool initializeWinsock();

    /**
     * @brief Cleans up the socket library (e.g., Winsock on Windows).
     * This should be called when socket operations are no longer needed on Windows.
     * On POSIX systems, this might be a no-op.
     */
    void cleanupWinsock();

    /**
     * @brief Sets the given socket to non-blocking mode.
     * Non-blocking sockets allow operations like `recv` to return immediately
     * if no data is available, rather than waiting.
     * @param sock The socket descriptor to set to non-blocking.
     * @return True if the socket was successfully set to non-blocking, false on error.
     */
    bool setNonBlocking(SOCKET sock);
};

/**
 * @class AutomatonCommunicationManager
 * @brief Manages network communication from the perspective of an automaton process (server-side).
 *
 * This class handles listening for incoming connections from a GUI client,
 * sending messages to the connected client, and receiving messages from it.
 * It typically acts as a server in a client-server communication model.
 */
class AutomatonCommunicationManager : public CommunicationManager {
private:
    struct sockaddr_in server_addr; ///< Address structure for the server (this automaton).
    struct sockaddr_in client_addr; ///< Address structure for the connected client.
    socklen_t client_len = sizeof(client_addr); ///< Length of the client address structure.
    bool client_addr_valid = false; ///< Flag indicating if `client_addr` currently holds a valid client address.
    int listening_port = -1;        ///< The port number this automaton manager is listening on.

public:
    /**
     * @brief Constructs an AutomatonCommunicationManager object.
     *        Initializes Winsock if on Windows.
     */
    AutomatonCommunicationManager();

    /**
     * @brief Destructor for AutomatonCommunicationManager.
     *        Ensures the socket is closed and Winsock is cleaned up if on Windows.
     */
    ~AutomatonCommunicationManager();

    /**
     * @brief Checks if the communication manager has been successfully initialized
     *        (e.g., underlying socket system is ready and listening socket potentially set up).
     * @return True if initialized and ready, false otherwise.
     */
    bool IsInitialized() const;

    /**
     * @brief Starts listening for incoming connections on the specified port.
     * This method sets up a listening socket, binds it to the port, and prepares
     * to accept a client connection.
     * @param port The port number to listen on.
     * @throws CommunicationException if starting the listener fails (e.g., port in use).
     */
    void StartListening(int port);

    /**
     * @brief Sends a message to the currently connected client.
     * @param message The string message to send.
     * @return True if the message was sent successfully, false otherwise (e.g., not connected, send error).
     */
    bool SendMessageToClient(const std::string& message);

    /**
     * @brief Attempts to receive a message from the connected client.
     * This method might be blocking or non-blocking depending on the socket configuration
     * and internal implementation (e.g., using `setNonBlocking`).
     * @param receivedMessage Output parameter; if a message is received, it's stored here.
     * @return True if a message was successfully received, false if no message was available
     *         (for non-blocking) or an error occurred.
     */
    bool ReceiveMessage(std::string& receivedMessage);

    /**
     * @brief Shuts down the communication channel.
     * This typically involves closing the connected client socket and the listening socket.
     */
    void Shutdown();
};

/**
 * @class GUICommunicationManager
 * @brief Manages network communication from the perspective of a GUI client.
 *
 * This class handles connecting to an automaton process (server), sending messages
 * to it, and receiving messages from it. It acts as a client in a
 * client-server communication model.
 */
class GUICommunicationManager : public CommunicationManager {
private:
    struct sockaddr_in server_addr; ///< Address structure for the server (automaton process) to connect to.
    std::string server_host;        ///< Hostname or IP address of the automaton server.
    int server_port = -1;           ///< Port number of the automaton server.

public:
    /**
     * @brief Constructs a GUICommunicationManager object.
     *        Initializes Winsock if on Windows.
     */
    GUICommunicationManager();

    /**
     * @brief Destructor for GUICommunicationManager.
     *        Ensures the socket is closed and Winsock is cleaned up if on Windows.
     */
    ~GUICommunicationManager();

    /**
     * @brief Initializes the manager and attempts to connect to the specified automaton server.
     * @param automatonHost The hostname or IP address of the automaton server.
     * @param automatonPort The port number on which the automaton server is listening.
     * @throws CommunicationException if connection fails.
     */
    void Initialize(const std::string& automatonHost, int automatonPort);

    /**
     * @brief Sends a message to the connected automaton server.
     * @param message The string message to send.
     * @return True if the message was sent successfully, false otherwise (e.g., not connected, send error).
     */
    bool SendMessageToServer(const std::string& message);

    /**
     * @brief Attempts to receive a message from the automaton server.
     * This method might be blocking or non-blocking depending on the socket configuration.
     * @param receivedMessage Output parameter; if a message is received, it's stored here.
     * @return True if a message was successfully received, false if no message was available
     *         (for non-blocking) or an error occurred.
     */
    bool ReceiveMessage(std::string& receivedMessage);

    /**
     * @brief Shuts down the communication channel.
     * This involves closing the connected server socket.
     */
    void Shutdown();

    /**
     * @brief Gets the server port this manager is configured to communicate with.
     * Useful for comparison or logging purposes.
     * @return The server port number.
     */
    int server_port_for_send_compare() const { return server_port; }
};

#endif // COMMUNICATIONMANAGER_H