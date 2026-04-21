/**
 * @file AutomatModel.cpp
 * @brief Implements the MooreAutomatonModel class for managing Moore automata
 *        and their components (states, transitions, inputs, outputs, variables).
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "AutomatModel.h"
#include <QtWidgets/QFileDialog>
#include <QApplication>
#include <QDebug>     
#include <QFile>     
#include <QTextStream> 

MooreAutomatonModel::MooreAutomatonModel(QObject* parent)
    : QObject(parent)
{ }

void MooreAutomatonModel::updateFromQml(const QVariantList& statesData,
                                        const QVariantList& transitionsData,
                                        const QVariantList& inputsData,
                                        const QVariantList& outputsData,
                                        const QVariantList& variablesData,
                                        const QString startStateName) {
    qDeleteAll(m_states);
    qDeleteAll(m_transitions);
    m_states.clear();
    m_transitions.clear();
    m_inputs.clear();
    m_statesList.clear();
    m_transitionsList.clear();
    m_inputsList.clear();

    MooreAutomaton automaton;
    automaton.setName(m_name.toStdString());
    automaton.setComment(m_comment.toStdString()); 


    for (const QVariant& stateVar : statesData) {
        QVariantMap stateMap = stateVar.toMap();
        int id = stateMap["id"].toInt();
        QString label = stateMap["label"].toString();
        QString output = stateMap["output"].toString();

        automaton.addState(id, label.toStdString(), output.toStdString(), startStateName.toStdString() == label.toStdString());
        if( startStateName.toStdString() == label.toStdString())
        {
            qDebug()<<label << "Start state found";
        }
    }
    for (const QVariant& variableVar : variablesData) {
        QVariantMap variableMap = variableVar.toMap();
        QString name = variableMap["Name"].toString();
        QString defValue = variableMap["Value"].toString();
        qDebug() << "CPP VARIABLE SYNC" << name << defValue;
        automaton.addVariable(name.toStdString(),defValue.toStdString());
    }

    for (const QVariant& transitionVar : transitionsData) {
        QVariantMap transMap = transitionVar.toMap();
        int fromState = transMap["fromState"].toInt();
        int toState = transMap["toState"].toInt();
        qDebug() << "MooreAutomatonModel: Raw transition input from QML:" << transMap["input"].toString()
                 << "FROM stateID:" << fromState << "TO stateID:" << toState;
        QString fullInputString = transMap["input"].toString().trimmed();
        qDebug() << "Raw transition input from QML (trimmed):" << fullInputString;

        std::string eventNameStr = "";
        std::string conditionStr = "";
        int delayValue = 0;

        if (!fullInputString.isEmpty()) {
            if (fullInputString.startsWith("@")) {
                eventNameStr = "";
                QString detailPart = fullInputString.mid(1).trimmed();
                bool ok;
                int numDelay = detailPart.toInt(&ok);
                if (ok) {
                    delayValue = numDelay;
                    conditionStr = "";
                } else { 

                    conditionStr = detailPart.toStdString();
                    delayValue = 0;

                }
            } else {
                int bracketPos = fullInputString.indexOf('[');

                if (bracketPos == 0) {

                    eventNameStr = "";

                    if (fullInputString.startsWith("[") && fullInputString.endsWith("]")) {
                        conditionStr = fullInputString.mid(1, fullInputString.length() - 2).trimmed().toStdString();
                    } else {
                        conditionStr = fullInputString.toStdString(); 
                        qWarning() << "Warning: Epsilon transition condition malformed:" << fullInputString;
                    }
                } else if (bracketPos > 0) {
 
                    eventNameStr = fullInputString.left(bracketPos).trimmed().toStdString();
                    QString conditionWithBrackets = fullInputString.mid(bracketPos).trimmed();


                    if (conditionWithBrackets.startsWith("[") && conditionWithBrackets.endsWith("]")) {
                        conditionStr = conditionWithBrackets.mid(1, conditionWithBrackets.length() - 2).trimmed().toStdString();
                    } else {
  
                        conditionStr = conditionWithBrackets.toStdString();
                        qWarning() << "Warning: Transition condition from QML seemed to have a bracket start but not a proper [condition] format:" << conditionWithBrackets;
                    }

                } else {

                    eventNameStr = fullInputString.toStdString();
                    conditionStr = ""; 
                }
            }
        }

        qDebug() << "MooreAutomatonModel Parsing transition: Full='" << transMap["input"].toString()
                 << "', Event='" << QString::fromStdString(eventNameStr)
                 << "', Condition='" << QString::fromStdString(conditionStr)
                 << "', Delay=" << delayValue;

        automaton.addTransition(fromState, toState, eventNameStr, conditionStr, delayValue);
    }

    for (const QVariant& inputVar : inputsData) {
        QString input = inputVar.toString();
        automaton.addInput(input.toStdString());
    }

    qDebug() << "updateFromQml: Processing" << outputsData.count() << "outputs from QML data.";
    for (const QVariant& outputVar : outputsData) {
        automaton.addOutput(outputVar.toString().toStdString());
        qDebug() << "updateFromQml: Added output to temp_automaton:" << outputVar.toString();
    }

    loadFromCppAutomaton(automaton);
}

void MooreAutomatonModel::loadFromCppAutomaton(const MooreAutomaton& automaton) {
    qDeleteAll(m_states);
    qDeleteAll(m_transitions);
    m_states.clear();
    m_transitions.clear();
    m_inputs.clear();
    m_variables.clear();
    m_statesList.clear();
    m_transitionsList.clear();
    m_inputsList.clear();
    m_variablesList.clear();
    m_outputs.clear();     
    m_outputsList.clear();

    m_name = QString::fromStdString(automaton.getName());
    m_comment = QString::fromStdString(automaton.getComment());

   
    m_startStateName = "";
    int initialId = automaton.getInitialStateId();
    if (initialId != -1) {
        try {
            m_startStateName = QString::fromStdString(automaton.getStateName(initialId));
        } catch (const std::out_of_range& e) {
            qWarning() << "Could not get name for initial state ID on loadFromCppAutomaton:" << initialId;
        }
    }


    const auto& stateList = automaton.getStates();
    for (const auto& state : stateList) {
        qDebug() << "LOADING1111 (State): " << QString::fromStdString(state.getName());
        StateModel* stateModel = new StateModel(state, this);
        m_states.append(stateModel);
        m_statesList.append(QVariant::fromValue(stateModel));
    }

    for (const auto& variable_pair : automaton.getVariables()) {
        VariableModel* varModel = new VariableModel();
        varModel->setName(QString::fromStdString(variable_pair.first));
        varModel->setValue(QString::fromStdString(variable_pair.second));
        m_variables.append(varModel);
        m_variablesList.append(QVariant::fromValue(varModel));
    }

    const auto& transitionList = automaton.getTransitions();
    for (const auto& transition : transitionList) {
        TransitionModel* transModel = new TransitionModel(transition, this);
        m_transitions.append(transModel);
        m_transitionsList.append(QVariant::fromValue(transModel));
    }

    const auto& inputList = automaton.getInputs();
    for (const auto& input : inputList) {
        QString inputStr = QString::fromStdString(input);
        m_inputs.append(inputStr);
        m_inputsList.append(inputStr);
    }

    const auto& outputListCpp = automaton.getOutputs(); 
    for (const auto& output_name : outputListCpp) {
        QString outputStr = QString::fromStdString(output_name);
        m_outputs.append(outputStr);     
        m_outputsList.append(outputStr);
        qDebug() << "MooreAutomatonModel::loadFromCppAutomaton: Loaded output name:" << outputStr;
    }

    emit statesChanged();
    emit transitionsChanged();
    emit inputsChanged();
    emit variablesChanged(); 
    emit outputsChanged();
}
