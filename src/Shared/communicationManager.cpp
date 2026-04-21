/**
 * @file communicationManager.cpp
 * @brief Implementation of the CommunicationManager and its derived classes.
 * @author Sofiia Kucherenko (xkucer0v)
 */

#include "communicationManager.h"
#include <iostream> 
#include <vector>
#include <sstream>
#include <cstring> // For memset, strerror
#include <netdb.h> 

const int BUFFER_SIZE = 1400;

// --- CommunicationManager Base Class ---

// Ensure initializeWinsock throws on failure as discussed
// bool CommunicationManager::initializeWinsock() { // Original if it returned bool
bool CommunicationManager::initializeWinsock() {    // Preferred: throws on failure
    #ifdef _WIN32
        WSADATA wsaData;
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0) {
            throw CommunicationException("WSAStartup failed: " + std::to_string(result));
            // return false; // If original returned bool
        }
    #endif
    // return true; // If original returned bool
}

void CommunicationManager::cleanupWinsock() {
    #ifdef _WIN32
        WSACleanup();
    #endif
}

// setNonBlocking remains the same
bool CommunicationManager::setNonBlocking(SOCKET sock) {
    #ifdef _WIN32
        unsigned long mode = 1; 
        if (ioctlsocket(sock, FIONBIO, &mode) != 0) {
            std::cerr << "CommunicationManager: ioctlsocket FIONBIO failed. Error: " << WSAGetLastError() << std::endl;
            return false;
        }
    #else // POSIX
        int flags = fcntl(sock, F_GETFL, 0);
        if (flags == -1) {
            std::cerr << "CommunicationManager: fcntl F_GETFL failed. Error: " << errno << " (" << strerror(errno) << ")" << std::endl;
            return false;
        }
        if (fcntl(sock, F_SETFL, flags | O_NONBLOCK) == -1) {
            std::cerr << "CommunicationManager: fcntl F_SETFL O_NONBLOCK failed. Error: " << errno << " (" << strerror(errno) << ")" << std::endl;
            return false;
        }
    #endif
    return true;
}

std::string CommunicationManager::encodeMessage(const std::map<std::string, std::string>& data) {
    // ... (remains the same)
    std::stringstream ss;
    for (const auto& pair : data) {
        ss << "\"" << pair.first << "\":\"" << pair.second << "\";";
    }
    return ss.str();
}

std::map<std::string, std::string> CommunicationManager::decodeMessage(const std::string& message) {
    // ... (remains the same)
    std::map<std::string, std::string> data;
    std::string msg_copy = message;
    size_t pos = 0;
    std::string token;
    const std::string delimiter = ";";

    while ((pos = msg_copy.find(delimiter)) != std::string::npos) {
        token = msg_copy.substr(0, pos);
        size_t colon_pos = token.find(':');
        if (colon_pos != std::string::npos && token.length() > 4) { 
            std::string key = token.substr(1, colon_pos - 2); 
            std::string value = token.substr(colon_pos + 2, token.length() - colon_pos - 3); 
            if (!key.empty()) { 
                 data[key] = value;
            } else {
                 std::cerr << "CommunicationManager::decodeMessage Warning: Empty key found: " << token << std::endl;
            }
        } else {
             std::cerr << "CommunicationManager::decodeMessage Warning: Malformed token: " << token << std::endl;
        }
        msg_copy.erase(0, pos + delimiter.length());
    }
    return data;
}


// --- AutomatonCommunicationManager Implementation ---

AutomatonCommunicationManager::AutomatonCommunicationManager() : CommunicationManager() {
    // sockfd is initialized to INVALID_SOCKET by CommunicationManager's member initialization
    // if SOCKET is int and INVALID_SOCKET is -1.
    // If SOCKET is unsigned, it might be different. Let's ensure it.
    sockfd = INVALID_SOCKET;
    initialized = false;
    client_addr_valid = false;
    listening_port = -1;
    std::cout << "AutomatonCommMgr CONSTRUCTOR: sockfd initialized to " << sockfd << std::endl;
}

AutomatonCommunicationManager::~AutomatonCommunicationManager() {
    std::cout << "AutomatonCommMgr DESTRUCTOR: Calling Shutdown." << std::endl;
    Shutdown();
}

void AutomatonCommunicationManager::StartListening(int port) {
    if (initialized) {
        std::cout << "AutomatonCommMgr::StartListening: Already initialized on port " 
                  << listening_port << ". Shutting down previous." << std::endl;
        Shutdown(); 
    }
    client_addr_valid = false; 
    listening_port = -1;       

    std::cout << "AutomatonCommMgr::StartListening: Attempting for port " << port << ". Current sockfd: " << sockfd << std::endl;

    try {
        initializeWinsock(); // Throws on Windows if WSAStartup fails
        std::cout << "AutomatonCommMgr::StartListening: Winsock initialized (Windows) or no-op (POSIX)." << std::endl;

        // 1. Create the socket
        sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); 
        
        std::cout << "AutomatonCommMgr::StartListening: socket() call returned sockfd = " << sockfd << std::endl;

        if (sockfd == INVALID_SOCKET) {
            int error_code = WSAGetLastError(); 
            std::string error_msg = "AutomatonCommMgr::StartListening: socket() creation FAILED. sockfd is INVALID_SOCKET. Error: " 
                                  + std::to_string(error_code);
            #ifndef _WIN32 // On POSIX, strerror is available
                error_msg += " (" + std::string(strerror(error_code)) + ")";
            #endif
            std::cerr << error_msg << std::endl;
            throw CommunicationException(error_msg);
        }
        std::cout << "AutomatonCommMgr::StartListening: Socket created successfully (sockfd = " << sockfd << ")." << std::endl;


        // 2. Set socket to non-blocking
        if (!setNonBlocking(sockfd)) { // setNonBlocking now logs its own errors
             int error_code = WSAGetLastError();
             std::string error_msg = "AutomatonCommMgr::StartListening: setNonBlocking FAILED. Error: " + std::to_string(error_code);
             closesocket(sockfd); 
             sockfd = INVALID_SOCKET; // Mark as invalid after closing
             throw CommunicationException(error_msg);
        }
        std::cout << "AutomatonCommMgr::StartListening: Socket (sockfd=" << sockfd << ") set to non-blocking." << std::endl;

        // 3. Prepare the server address structure
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_addr.s_addr = htonl(INADDR_ANY); 
        server_addr.sin_port = htons(static_cast<unsigned short>(port)); 

        std::cout << "AutomatonCommMgr::StartListening: Server address configured for INADDR_ANY, port " << port 
                  << " (sockfd=" << sockfd << ")." << std::endl;

        // 4. Bind the socket
        if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
            int error_code = WSAGetLastError();
            std::string error_msg = "AutomatonCommMgr::StartListening: bind() FAILED for port " + std::to_string(port) 
                                  + " on sockfd=" + std::to_string(sockfd) + ". Error: " + std::to_string(error_code);
            #ifndef _WIN32
                error_msg += " (" + std::string(strerror(error_code)) + ")";
            #endif
            std::cerr << error_msg << std::endl;
            closesocket(sockfd);
            sockfd = INVALID_SOCKET;
            throw CommunicationException(error_msg);
        }
        std::cout << "AutomatonCommMgr::StartListening: Socket (sockfd=" << sockfd << ") bound successfully to port " << port << "." << std::endl;

        initialized = true;
        listening_port = port; 
        std::cout << "Automaton Manager: SUCCESSFULLY LISTENING on UDP port " << port << " (sockfd: " << sockfd << ")" << std::endl;

    } catch (const CommunicationException& e) { 
        std::cerr << "AutomatonCommMgr::StartListening: CommunicationException caught: " << e.what() << std::endl;
        cleanupWinsock(); 
        if (sockfd != INVALID_SOCKET) { 
            closesocket(sockfd);
            sockfd = INVALID_SOCKET;
        }
        // Do not re-throw here if Interpret::Run is catching it.
        // Let the caller (Interpret::Run) handle the exception.
        throw; // Re-throw to allow Interpret::Run to catch it.
    } catch (const std::exception& e) { 
        std::cerr << "AutomatonCommMgr::StartListening: std::exception caught: " << e.what() << std::endl;
        cleanupWinsock();
        if (sockfd != INVALID_SOCKET) { closesocket(sockfd); sockfd = INVALID_SOCKET; }
        throw CommunicationException("Automaton StartListening encountered a standard exception: " + std::string(e.what())); 
    } catch (...) { 
        std::cerr << "AutomatonCommMgr::StartListening: Unknown exception caught." << std::endl;
        cleanupWinsock();
        if (sockfd != INVALID_SOCKET) { closesocket(sockfd); sockfd = INVALID_SOCKET; }
        throw CommunicationException("Automaton StartListening encountered an unknown exception."); 
    }
}

bool AutomatonCommunicationManager::SendMessageToClient(const std::string& message) {
    // ... (Make sure to log current sockfd here if debugging send issues) ...
    // std::cout << "AutomatonCommMgr::SendMessageToClient: Current sockfd = " << sockfd << std::endl;
    if(!initialized) {
        std::cerr << "AutomatonCommMgr::SendMessageToClient: ERROR: NOT INITIALIZED (initialized flag is false)" << std::endl;
        return false;
    }
    if (sockfd == INVALID_SOCKET) {
        std::cerr << "AutomatonCommMgr::SendMessageToClient: ERROR: sockfd is INVALID_SOCKET." << std::endl;
        return false;
    }
    if (!client_addr_valid) {
        std::cerr << "AutomatonCommMgr::SendMessageToClient: Error: Cannot send, client address not yet known." << std::endl;
        return false;
    }
    // ... (rest of SendMessageToClient remains the same) ...
    if (message.length() > BUFFER_SIZE) {
         std::cerr << "Warning: Message too large (" << message.length() << " bytes), might be truncated or fail." << std::endl;
    }
    int bytes_sent = sendto(sockfd, message.c_str(), message.length(), 0,
                           (struct sockaddr*)&client_addr, client_len);
    if (bytes_sent == SOCKET_ERROR) {
        int err = WSAGetLastError();
        std::cerr << "Error: Automaton sendto failed. Error: " << err << " (" << strerror(err) << ")" << std::endl;
        return false;
    }
    if (bytes_sent != (int)message.length()) {
         std::cerr << "Warning: Automaton sendto sent " << bytes_sent << " bytes, expected " << message.length() << std::endl;
    }
    std::cout << "AutomatonCommMgr::SendMessageToClient: Sent " << bytes_sent << " bytes: [" << message << "]" << std::endl;
    return true;
}

bool AutomatonCommunicationManager::ReceiveMessage(std::string& receivedMessage) {
    if (!initialized || sockfd == INVALID_SOCKET) {
        // This is not an error if called in a polling loop before initialization is complete.
        // If it happens *after* StartListening should have completed, then it's an issue.
        // std::cerr << "AutomatonCommMgr::ReceiveMessage: Not initialized or socket invalid. sockfd=" << sockfd << ", initialized=" << initialized << std::endl;
        return false;
    }
    // Log sockfd value just before recvfrom
    std::cout << "AutomatonCommMgr::ReceiveMessage: Attempting recvfrom on sockfd = " << sockfd 
              << " (Port: " << listening_port << ")" << std::endl; // Add port for clarity

    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    struct sockaddr_in sender_addr;
    socklen_t sender_len = sizeof(sender_addr);

    int bytes_received = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr*)&sender_addr, &sender_len);

    if (bytes_received > 0) {
        receivedMessage.assign(buffer, bytes_received);
        client_addr = sender_addr; 
        client_len = sender_len;
        client_addr_valid = true;
        std::cout << "AutomatonCommMgr::ReceiveMessage - SUCCESS: Received " << bytes_received << " bytes from "
                  << inet_ntoa(sender_addr.sin_addr) << ":" << ntohs(sender_addr.sin_port) // Log sender
                  << " Data: [" << receivedMessage << "]" << std::endl;
        return true;
    } else if (bytes_received == 0) {
        // std::cout << "AutomatonCommMgr::ReceiveMessage: recvfrom returned 0 (graceful shutdown by peer?)." << std::endl; // Usually not for UDP
        return false; 
    } else { // SOCKET_ERROR (bytes_received == -1)
        int error = WSAGetLastError();
        if (error == WSAEWOULDBLOCK || error == EAGAIN) {
             // This is normal for non-blocking, no data pending
             // std::cout << "AutomatonCommMgr::ReceiveMessage: recvfrom: No data pending (EAGAIN/WSAEWOULDBLOCK)." << std::endl; // Can be very verbose
        } else {
             // This is a real socket error
             std::cerr << "AutomatonCommMgr::ReceiveMessage: recvfrom FAILED on sockfd=" << sockfd << ". Error code: " << error;
            #ifndef _WIN32
                std::cerr << " (" << strerror(error) << ")";
            #endif
            std::cerr << std::endl;
        }
        return false;
    }
}

void AutomatonCommunicationManager::Shutdown() {
    std::cout << "AutomatonCommMgr::Shutdown: Shutting down socket " << sockfd << std::endl;
    if (sockfd != INVALID_SOCKET) {
        closesocket(sockfd);
        sockfd = INVALID_SOCKET; // Explicitly mark as invalid
    }
    initialized = false;
    client_addr_valid = false;
    listening_port = -1;
    cleanupWinsock(); 
    std::cout << "Automaton Manager (AutomatonCommMgr instance): Shutdown complete." << std::endl;
}

bool AutomatonCommunicationManager::IsInitialized() const {
    return initialized && (sockfd != INVALID_SOCKET);
}


// --- GUICommunicationManager Implementation ---
// (Add similar sockfd logging in Initialize and SendMessageToServer if GUI side also has issues)

GUICommunicationManager::GUICommunicationManager() : CommunicationManager() {
    sockfd = INVALID_SOCKET;
    initialized = false;
    server_port = -1;
    std::cout << "GUICommMgr CONSTRUCTOR: sockfd initialized to " << sockfd << std::endl;
}


GUICommunicationManager::~GUICommunicationManager() {
    std::cout << "GUICommMgr DESTRUCTOR: Calling Shutdown." << std::endl;
    Shutdown();
}

void GUICommunicationManager::Initialize(const std::string& automatonHost, int automatonPort) {
    if (initialized) {
        std::cout << "GUICommMgr::Initialize: Already initialized for " << server_host << ":" << server_port 
                  << ". Shutting down previous." << std::endl;
        Shutdown();
    }
    server_host = automatonHost;
    server_port = automatonPort;
    std::cout << "GUICommMgr::Initialize: Attempting for host " << automatonHost << " port " << automatonPort 
              << ". Current sockfd: " << sockfd << std::endl;

    try {
        initializeWinsock();
        std::cout << "GUICommMgr::Initialize: Winsock initialized (Windows) or no-op (POSIX)." << std::endl;

        sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        std::cout << "GUICommMgr::Initialize: socket() call returned sockfd = " << sockfd << std::endl;

        if (sockfd == INVALID_SOCKET) {
            int error_code = WSAGetLastError();
            std::string error_msg = "GUICommMgr::Initialize: socket() creation FAILED. Error: " + std::to_string(error_code);
            #ifndef _WIN32
                error_msg += " (" + std::string(strerror(error_code)) + ")";
            #endif
            std::cerr << error_msg << std::endl;
            throw CommunicationException(error_msg);
        }
        std::cout << "GUICommMgr::Initialize: Socket created successfully (sockfd = " << sockfd << ")." << std::endl;

        if (!setNonBlocking(sockfd)) {
             int error_code = WSAGetLastError();
             std::string error_msg = "GUICommMgr::Initialize: setNonBlocking FAILED. Error: " + std::to_string(error_code);
             closesocket(sockfd);
             sockfd = INVALID_SOCKET;
             throw CommunicationException(error_msg);
        }
        std::cout << "GUICommMgr::Initialize: Socket (sockfd=" << sockfd << ") set to non-blocking." << std::endl;
        
        // ***** NEW: Bind the GUI socket to an ephemeral port (or a specific one if desired) *****
        struct sockaddr_in gui_local_addr;
        memset(&gui_local_addr, 0, sizeof(gui_local_addr));
        gui_local_addr.sin_family = AF_INET;
        gui_local_addr.sin_addr.s_addr = htonl(INADDR_ANY); // Listen on any local interface
        gui_local_addr.sin_port = htons(0); // 0 means OS picks an available ephemeral port

        if (bind(sockfd, (struct sockaddr*)&gui_local_addr, sizeof(gui_local_addr)) == SOCKET_ERROR) {
            int error_code = WSAGetLastError();
            std::string error_msg = "GUICommMgr::Initialize: bind() client socket FAILED. Error: " + std::to_string(error_code);
            closesocket(sockfd);
            sockfd = INVALID_SOCKET;
            throw CommunicationException(error_msg);
        }
        std::cout << "GUICommMgr::Initialize: Client socket (sockfd=" << sockfd << ") bound to local ephemeral port." << std::endl;
        // ***** END NEW *****

        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(static_cast<unsigned short>(automatonPort));

        // Resolve hostname/IP
        #ifdef _WIN32
            ADDRINFO hints = {}; // Zero-initialize
            hints.ai_family = AF_INET; 
            hints.ai_socktype = SOCK_DGRAM;
            ADDRINFO* pResult = nullptr; // Renamed from result to avoid conflict
            if (getaddrinfo(automatonHost.c_str(), std::to_string(automatonPort).c_str(), &hints, &pResult) != 0) {
                 int error_code = WSAGetLastError(); // Or GetLastError() for getaddrinfo specific error on Windows
                 std::string error_msg = "GUICommMgr::Initialize: getaddrinfo FAILED for host " + automatonHost + ". Error: " + std::to_string(error_code);
                 closesocket(sockfd);
                 sockfd = INVALID_SOCKET;
                 throw CommunicationException(error_msg);
            }
            memcpy(&server_addr, pResult->ai_addr, pResult->ai_addrlen);
            freeaddrinfo(pResult);
        #else // POSIX
             // Try direct IP conversion first
             if (inet_pton(AF_INET, automatonHost.c_str(), &server_addr.sin_addr) <= 0) {
                // If inet_pton fails (not a valid IPv4 string or other error), try getaddrinfo
                struct addrinfo hints = {}; // Zero-initialize
                hints.ai_family = AF_INET; 
                hints.ai_socktype = SOCK_DGRAM;
                struct addrinfo* pResult = nullptr; // Renamed
                int gai_err = getaddrinfo(automatonHost.c_str(), std::to_string(automatonPort).c_str(), &hints, &pResult);
                if (gai_err != 0) {
                    std::string error_msg = "GUICommMgr::Initialize: getaddrinfo FAILED for host " + automatonHost 
                                          + ". Error: " + std::to_string(gai_err) + " (" + gai_strerror(gai_err) + ")";
                    closesocket(sockfd);
                    sockfd = INVALID_SOCKET;
                    throw CommunicationException(error_msg);
                }
                memcpy(&server_addr, pResult->ai_addr, pResult->ai_addrlen);
                freeaddrinfo(pResult);
             }
        #endif
        std::cout << "GUICommMgr::Initialize: Server address resolved for " << automatonHost << ":" << automatonPort << "." << std::endl;

        initialized = true;
        std::cout << "GUI Manager: Initialized. Target: " << automatonHost << ":" << automatonPort << " (sockfd: " << sockfd << ")" << std::endl;

    } catch (const CommunicationException& e) {
        std::cerr << "GUICommMgr::Initialize: CommunicationException caught: " << e.what() << std::endl;
        cleanupWinsock();
        if (sockfd != INVALID_SOCKET) { closesocket(sockfd); sockfd = INVALID_SOCKET; }
        throw; 
    } catch (const std::exception& e) {
        std::cerr << "GUICommMgr::Initialize: std::exception caught: " << e.what() << std::endl;
        cleanupWinsock();
        if (sockfd != INVALID_SOCKET) { closesocket(sockfd); sockfd = INVALID_SOCKET; }
        throw CommunicationException("GUI Initialize encountered a standard exception: " + std::string(e.what()));
    } catch (...) {
        std::cerr << "GUICommMgr::Initialize: Unknown exception caught." << std::endl;
        cleanupWinsock();
        if (sockfd != INVALID_SOCKET) { closesocket(sockfd); sockfd = INVALID_SOCKET; }
        throw CommunicationException("GUI Initialize encountered an unknown exception.");
    }
}

bool GUICommunicationManager::SendMessageToServer(const std::string& message) {
    // std::cout << "GUICommMgr::SendMessageToServer: Current sockfd = " << sockfd << std::endl; // Log current sockfd
    if (!initialized || sockfd == INVALID_SOCKET) {
        std::cerr << "GUICommMgr::SendMessageToServer: Error: Not initialized or socket invalid." << std::endl;
        return false;
    }
    // The server_addr.sin_port should already be in network byte order from Initialize()
    std::cout << "GUICommMgr::SendMessageToServer: About to send to port " << ntohs(server_addr.sin_port) 
              << " (sockfd: " << sockfd << "). Message: [" << message << "]" << std::endl;
    
    if (message.length() > BUFFER_SIZE) { /* ... warning ... */ }

    int bytes_sent = sendto(sockfd, message.c_str(), message.length(), 0,
                           (struct sockaddr*)&server_addr, sizeof(server_addr));

    if (bytes_sent == SOCKET_ERROR) {
        int err = WSAGetLastError();
        std::cerr << "GUICommMgr::SendMessageToServer: sendto FAILED. Error: " << err;
        #ifndef _WIN32
        std::cerr << " (" << strerror(err) << ")";
        #endif
        std::cerr << std::endl;
        return false;
    }
    if (bytes_sent != (int)message.length()) { /* ... warning ... */ }
    std::cout << "GUICommMgr::SendMessageToServer: Sent " << bytes_sent << " bytes. Returning TRUE." << std::endl;
    return true;
}

bool GUICommunicationManager::ReceiveMessage(std::string& receivedMessage) {
    if (!initialized || sockfd == INVALID_SOCKET) { return false; }

    // std::cout << "GUICommMgr::ReceiveMessage: Polling on sockfd=" << sockfd << std::endl; // Already have similar

    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);
    struct sockaddr_in sender_addr;
    socklen_t sender_len = sizeof(sender_addr);

    int bytes_received = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0, (struct sockaddr*)&sender_addr, &sender_len);

    if (bytes_received > 0) {
        receivedMessage.assign(buffer, bytes_received);
        // MORE DETAILED SUCCESS LOG
        std::cout << "+++++ GUICommMgr::ReceiveMessage - SUCCESS: Received " << bytes_received << " bytes from "
                  << inet_ntoa(sender_addr.sin_addr) << ":" << ntohs(sender_addr.sin_port)
                  << ". Data: [" << receivedMessage << "] +++++" << std::endl;
        return true;
    } else if (bytes_received == 0) {
        return false;
    } else {
        int error = WSAGetLastError();
        if (error == WSAEWOULDBLOCK || error == EAGAIN) {
            return false;
        } else {
            std::cerr << "----- GUICommMgr::ReceiveMessage: recvfrom FAILED. Error: " << error;
            #ifndef _WIN32
            std::cerr << " (" << strerror(error) << ")";
            #endif
            std::cerr << " -----" << std::endl;
            return false;
        }
    }
}

void GUICommunicationManager::Shutdown() {
    std::cout << "GUICommMgr::Shutdown: Shutting down socket " << sockfd << std::endl;
    if (sockfd != INVALID_SOCKET) {
        closesocket(sockfd);
        sockfd = INVALID_SOCKET;
    }
    initialized = false;
    server_port = -1;
    server_host.clear();
    cleanupWinsock();
    std::cout << "GUI Manager: Shutdown complete." << std::endl;
}

// bool GUICommunicationManager::IsInitialized() const {
//     return initialized && (sockfd != INVALID_SOCKET);
// }