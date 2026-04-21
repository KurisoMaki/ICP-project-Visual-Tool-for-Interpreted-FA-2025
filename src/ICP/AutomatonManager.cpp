/**
 * @file AutomatonManager.cpp
 * @brief Implements the AutomatonManager class for managing automaton models,
 *        including loading, saving, and running automata.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "AutomatonManager.h"
#include "Interpret.h"
#include "parser.h"
#include <QtWidgets/QFileDialog>
#include <QApplication>
#include <QDebug>       
#include <QFile>       
#include <QTextStream>  
#include "AutomatonModel.h"
#include "random"
#include "NetworkController.h"
#include <QThread> 

AutomatonManager::AutomatonManager(QObject *parent)
    : QObject(parent), m_path("N/A")
{
}

AutomatonManager::~AutomatonManager()
{
}

QString AutomatonManager::path() const
{
    return m_path;
}

int AutomatonManager::port() const
{
    return m_port;
}

void AutomatonManager::setPort(int port)
{
    m_port = port;
    emit portChanged();
}

void AutomatonManager::setPath(const QString &path)
{
    if (m_path != path) {
        m_path = path;
        emit pathChanged();
    }
}

bool AutomatonManager::isRunning() const
{
    return m_isRunning;
}

int AutomatonManager::run()
{
    AutomatonListFacade facade = AutomatonListFacade();
    Interpret interpret = Interpret(convertGUIToShared(this->currentModel()));
    AutomatonModel saveModel = AutomatonModel();
    saveModel.name = this->currentModel()->name().toStdString();
    if(this->path().toStdString() == "N/A")
        this->saveModelToFile();
    saveModel.completePath = this->path().toStdString();
    int port = facade.SaveAutomaton(saveModel);
    interpret.RunDetached(port);
    return port;
}

void AutomatonManager::setIsRunning(bool running)
{
    m_isRunning = running;
    emit isRunningChanged();
}

MooreAutomatonModel* AutomatonManager::getModelFromFile()
{
    MooreAutomaton model = MooreAutomaton();
    std::vector<ParseError> errors;
    std::string filePath = path().toStdString();
    QString fileName = "N/A";
    QWidget *parentWidget = QApplication::activeWindow();
    if(this->path() == "N/A" || this->path() == "LOAD")
        fileName = QFileDialog::getOpenFileName(
            parentWidget,
            tr("Otevřít soubor"),
            QDir::homePath(),
            tr("Textové soubory (*.txt)")
            );
    else
        fileName = this->path();
    filePath = fileName.toStdString();
    qDebug() << fileName << " FILE NAME";
    Parser::loadFromFile(filePath, model,errors);
    this->setPath(fileName);
    this->setCurrentModel(convertSharedToGUI(model));
    return this->currentModel();
}

bool AutomatonManager::saveModelToFile()
{
    if (!m_currentModel) {
        qWarning() << "AutomatonManager::saveModelToFile: No current model to save.";
        return false;
    }

    MooreAutomaton* sharedModel = convertGUIToShared(m_currentModel);
    if (!sharedModel) {
        qWarning() << "AutomatonManager::saveModelToFile: Failed to convert GUI model to shared model.";
        return false; 
    }

    QWidget *parentWidget = QApplication::activeWindow();
    QString fileNameSuggestion = QString::fromStdString(sharedModel->getName());
    if (!fileNameSuggestion.endsWith(".txt", Qt::CaseInsensitive)) {
        fileNameSuggestion += ".txt";
    }

    QString fileName = QFileDialog::getSaveFileName(
        parentWidget,
        tr("Save Automaton Definition"),
        QDir::homePath() + "/" + fileNameSuggestion, 
        tr("Text files (*.txt)")
    );

    if (fileName.isEmpty()) {
        delete sharedModel; 
        return false;
    }

    QFileInfo fileInfo(fileName);
    if (fileInfo.suffix().toLower() != "txt") {
        fileName += ".txt";
        qDebug() << "Appended .txt, new filename:" << fileName;
    }

    AutomatonListFacade facade;
    std::vector<AutomatonModel> existingRegisteredAutomatons = facade.GetAllRunnignAutomatons();
    std::string newAutomatonNameFromFile = sharedModel->getName();
    std::string newAutomatonPath = fileName.toStdString();

    for (const auto& registeredAutomaton : existingRegisteredAutomatons) {
        if (registeredAutomaton.name == newAutomatonNameFromFile) {
            
            if (registeredAutomaton.completePath != newAutomatonPath) {
                qWarning() << "AutomatonManager::saveModelToFile: Name collision! The name '"
                           << QString::fromStdString(newAutomatonNameFromFile)
                           << "' is already used in the automaton registry by a different file: '"
                           << QString::fromStdString(registeredAutomaton.completePath)
                           << "'. Please choose a different name for your automaton (in the editor) or save to a different file.";
              
                delete sharedModel;
                return false;
            }
        }
    }

    this->setPath(fileName); 

    bool success = Parser::saveToFile(fileName.toStdString(), *sharedModel);

    if (success) {
        qDebug() << "Automaton saved successfully to" << fileName;
    } else {
        qWarning() << "Failed to save automaton to" << fileName;
    }

    delete sharedModel;
    return success;
}

void AutomatonManager::InitCurrentModelEmpty()
{
    this->setCurrentModel(new MooreAutomatonModel());
}
MooreAutomatonModel* AutomatonManager::convertSharedToGUI(MooreAutomaton automaton)
{
    MooreAutomatonModel* ret = new MooreAutomatonModel();

    ret->loadFromCppAutomaton(automaton);

    return ret;
}

MooreAutomaton* AutomatonManager::convertGUIToShared(const MooreAutomatonModel* model)
{
    MooreAutomaton* automaton = new MooreAutomaton();
    automaton->setName(model->name().toStdString());
    automaton->setComment(model->comment().toStdString());

    QVariantList modelInputs = model->inputs();
    for (const QVariant& input : modelInputs) {
        automaton->addInput(input.toString().toStdString());
    }
    QVariantList modelStates = model->states();
    for (const QVariant& stateVar : modelStates) {
        QObject* stateObj = qvariant_cast<QObject*>(stateVar);
        StateModel* state = qobject_cast<StateModel*>(stateObj);

        if (state) {
            bool isInitial = false;
            automaton->addState(
                state->id(),
                state->name().toStdString(),
                state->output().toStdString(),
                state->isInitial()
                );
        }
    }
    QVariantList modelTransitions = model->transitions();
    for (const QVariant& transVar : modelTransitions) {
        QObject* transObj = qvariant_cast<QObject*>(transVar);
        TransitionModel* transition = qobject_cast<TransitionModel*>(transObj);

        if (transition) {
            automaton->addTransition(
                transition->fromState(),
                transition->toState(),
                transition->input().toStdString(),
                transition->condition().toStdString(),
                transition->delay()
                );
        }
    }
    QVariantList modelVariables = model->variables();
    for (const QVariant& varVar : modelVariables) {
        QObject* varObj = qvariant_cast<QObject*>(varVar);
        VariableModel* variable = qobject_cast<VariableModel*>(varObj);

        if (variable) {
            automaton->addVariable(
                variable->name().toStdString(),
                variable->value().toStdString()
                );
        }
    }

    QVariantList modelOutputs = model->outputs(); 
    qDebug() << "convertGUIToShared: GUI Model has" << modelOutputs.count() << "outputs defined.";
    for (const QVariant& outputVar : modelOutputs) {
        std::string outputName = outputVar.toString().toStdString();
        automaton->addOutput(outputName);
        qDebug() << "convertGUIToShared: Added output to shared automaton:" << QString::fromStdString(outputName);
    }

    qDebug() << "convertGUIToShared: Finished conversion. Shared automaton has" << automaton->getOutputs().size() << "outputs. First output if any:" << (automaton->getOutputs().empty() ? "NONE" : QString::fromStdString(automaton->getOutputs()[0]));
    return automaton;
}

void AutomatonManager::setNetworkController(NetworkController* controller) {
    m_mainNetworkController = controller;
}

bool AutomatonManager::requestSendShutdownSignal(int port) {
    qDebug() << "AutomatonManager: C++ request to send SHUTDOWN SIGNAL to automaton on port" << port;
    
    std::unique_ptr<GUICommunicationManager> tempCommMgr = std::make_unique<GUICommunicationManager>();
    
    try {
         tempCommMgr->Initialize("127.0.0.1", port);
    } catch (const CommunicationException& e) {
        qWarning() << "AutomatonManager (requestSendShutdownSignal): Temp CommMgr Init failed for port" << port << ":" << QString::fromStdString(e.what());
        return false;
    }

    QString shutdownMessage = "\"cmd\":\"shutdown\";";
    qDebug() << "AutomatonManager (requestSendShutdownSignal): Sending shutdown via TEMP CommMgr to port" << port << ":" << shutdownMessage;
    
    bool sent = tempCommMgr->SendMessageToServer(shutdownMessage.toStdString());
    
    if (sent) {
        qDebug() << "AutomatonManager (requestSendShutdownSignal): Shutdown message sent successfully via TEMP CommMgr to port" << port;
        
        QThread::msleep(20); 
        return true;
    } else {
        qWarning() << "AutomatonManager (requestSendShutdownSignal): Failed to send shutdown message via TEMP CommMgr to port" << port;
        return false;
    }
}

bool AutomatonManager::requestRemoveEntryFromFile(int port) {
    qDebug() << "AutomatonManager: C++ request to REMOVE automaton entry on port" << port << "from list file.";
    AutomatonListFacade facade;
    bool success = facade.RemoveAutomaton(port); 
    if (success) {
        qDebug() << "AutomatonManager: Facade successfully removed automaton record for port" << port;
    } else {
        qWarning() << "AutomatonManager: Facade failed to remove automaton record for port" << port << "or it was not found.";
    }
    return success;
}