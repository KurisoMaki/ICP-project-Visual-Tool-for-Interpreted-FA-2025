/**
 * @file NetworkController.cpp
 * @brief Implements the NetworkController and MessageReceiver classes for managing
 *        network communication with automaton processes.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "NetworkController.h"
#include <qdebug.h>
#include <qthread.h>
#include <QThread>

MessageReceiver::MessageReceiver(NetworkController* controller)
    : m_controller(controller), m_running(false)
{

}

void MessageReceiver::startReceiving() {
    m_running = true;
    long long loop_count = 0; 
    while (m_running) {
        if (loop_count % 100 == 0) { 
            qDebug() << "MessageReceiver: Still looping, count =" << loop_count;
        }
        loop_count++;

        std::string message = m_controller->ReceiveMessage();

        if (!message.empty()) {
            emit messageReceived(QString::fromStdString(message));
        }

        QThread::msleep(10);
    }
    qDebug() << "MessageReceiver: Loop exited. m_running is" << m_running;
}

void MessageReceiver::stopReceiving()
{
    m_running = false;
}

NetworkController::NetworkController(QObject* parent)
    : QObject(parent), m_receiverThread(nullptr), m_receiver(nullptr), m_isConnected(false)
{
    this->automatonCommunicationManager = GUICommunicationManager();
}

NetworkController::~NetworkController()
{
    stopListening();
}

bool NetworkController::sendMessage(const QString& message)
{
    if (!m_isConnected) {
        emit errorOccurred("Not connected to automaton");
        return false;
    }

    return SendMessage(message.toStdString());
}

bool NetworkController::connectToAutomaton(int port)
{
    qDebug() << "NetworkController::connectToAutomaton - Called for port:" << port;
    if (m_isConnected && this->automatonCommunicationManager.server_port_for_send_compare() == port) {
        qDebug() << "NetworkController::connectToAutomaton - Already connected to this port. Doing nothing new for connection.";
       
        if (m_receiverThread && m_receiverThread->isRunning()){
             qDebug() << "NetworkController::connectToAutomaton - Already listening.";
        } else {
             qDebug() << "NetworkController::connectToAutomaton - Was connected but not listening, starting listening.";
             
        }
        return true;
    }

    qDebug() << "NetworkController::connectToAutomaton - Stopping previous listening (if any).";
    stopListening(); 

    qDebug() << "NetworkController::connectToAutomaton - Calling C++ Connect for port:" << port;
    m_isConnected = Connect(port);
    emit connectionStatusChanged();

    if(m_isConnected) {
        qDebug() << "NetworkController::connectToAutomaton - C++ Connect successful for port:" << port;
    } else {
        qWarning() << "NetworkController::connectToAutomaton - C++ Connect FAILED for port:" << port;
    }
    return m_isConnected;
}

void NetworkController::startListening()
{
    if (!m_isConnected) {
        emit errorOccurred("Cannot start listening - not connected");
        qWarning() << "NetworkController::startListening - Attempted to start while not connected.";
        return;
    }

    if (m_receiverThread && m_receiverThread->isRunning()) { 
        qDebug() << "NetworkController::startListening - Already listening. Stopping and restarting for a clean state.";
       
        stopListening(); 
    }
    
    if (m_receiverThread) { delete m_receiverThread; m_receiverThread = nullptr; }
    if (m_receiver) { delete m_receiver; m_receiver = nullptr; }

    m_receiverThread = new QThread(this); 
    m_receiver = new MessageReceiver(this); 
    m_receiver->moveToThread(m_receiverThread);

    connect(m_receiver, &MessageReceiver::messageReceived, this, &NetworkController::onPrivateMessageReceived, Qt::QueuedConnection);
    connect(m_receiver, &MessageReceiver::error, this, &NetworkController::onPrivateErrorOccurred, Qt::QueuedConnection);
    connect(m_receiverThread, &QThread::finished, m_receiver, &QObject::deleteLater);

    connect(m_receiverThread, &QThread::started, m_receiver, &MessageReceiver::startReceiving);

    m_receiverThread->start();
    qDebug() << "NetworkController::startListening - MessageReceiver thread started for port:" << this->automatonCommunicationManager.server_port_for_send_compare();
}

void NetworkController::onPrivateMessageReceived(const QString& message) {

    qDebug() << "NetworkController::onPrivateMessageReceived in thread:" << QThread::currentThreadId() << " emitting messageReceived for QML.";
    emit messageReceived(message); 
}

void NetworkController::onPrivateErrorOccurred(const QString& errorMsg) {
    qDebug() << "NetworkController::onPrivateErrorOccurred in thread:" << QThread::currentThreadId() << " emitting errorOccurred for QML.";
    emit errorOccurred(errorMsg);
}

bool NetworkController::SendMessage(std::string message)
{
    return this->automatonCommunicationManager.SendMessageToServer(message);
}
std::string NetworkController::ReceiveMessage()
{
    std::string message;
    this->automatonCommunicationManager.ReceiveMessage(message);
    return message;
}
bool NetworkController::Connect(int AutomatonProcessPort)
{
    try{

        this->automatonCommunicationManager.Initialize("127.0.0.1",AutomatonProcessPort);
    }
    catch(CommunicationException ex)
    {
        qDebug() << "CONNECTION COULD NOT BE ESTABILISHED\n";
    }
    return true;
}

void NetworkController::stopListening()
{
    qDebug() << "NetworkController::stopListening called.";
    if (m_receiver) {
        qDebug() << "NetworkController: Telling MessageReceiver to stop.";
        m_receiver->stopReceiving();
    }

    if (m_receiverThread) {
        qDebug() << "NetworkController: Quitting and waiting for MessageReceiver thread to finish.";
        m_receiverThread->quit();
        if (!m_receiverThread->wait(5000)) {
             qWarning() << "NetworkController: MessageReceiver thread did not finish in time!";

        } else {
             qDebug() << "NetworkController: MessageReceiver thread finished.";
        }
    }

    m_receiver = nullptr;
    m_receiverThread = nullptr;
    qDebug() << "NetworkController::stopListening finished.";
}
