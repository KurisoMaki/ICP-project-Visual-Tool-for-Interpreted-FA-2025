/**
 * @file AutomatModel.h
 * @brief Defines Qt/QML models for representing automaton components (States, Transitions, Variables)
 *        and the main MooreAutomatonModel for interaction with the QML UI.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef AUTOMATMODEL_H
#define AUTOMATMODEL_H

#include <QObject>
#include <QString>
#include <QQmlListProperty>
#include <QPoint>
#include <QVariantMap>
#include <QVariantList>
#include <automat.h> // Assuming this includes State and Transition from your core library

/**
 * @class StateModel
 * @brief Represents a single state within a Moore automaton, adapted for QML.
 *
 * This class wraps the core `State` data and adds QML-bindable properties,
 * including its ID, name, output, initial status, and UI position.
 */
class StateModel : public QObject {
    Q_OBJECT
    /** @brief The unique identifier of the state. (Read-only) */
    Q_PROPERTY(int id READ id CONSTANT)
    /** @brief The display name/label of the state. (Read-only) */
    Q_PROPERTY(QString name READ name CONSTANT)
    /** @brief The output associated with this Moore state. (Read-only) */
    Q_PROPERTY(QString output READ output CONSTANT)
    /** @brief True if this state is the initial state of the automaton. (Read-only) */
    Q_PROPERTY(bool isInitial READ isInitial CONSTANT)
    /** @brief The graphical position of the state in the QML view. (Read-Write, Notifies on change) */
    Q_PROPERTY(QPoint position READ position WRITE setPosition NOTIFY positionChanged)

public:
    /**
     * @brief Default constructor for StateModel.
     * Initializes with invalid ID and default values.
     * @param parent The parent QObject, typically null or the containing model.
     */
    StateModel(QObject* parent = nullptr) : QObject(parent), m_id(-1), m_isInitial(false) {}

    /**
     * @brief Constructs a StateModel from a core `State` object.
     * @param state The core `State` object from the automaton logic.
     * @param parent The parent QObject.
     */
    StateModel(const State& state, QObject* parent = nullptr)
        : QObject(parent),
        m_id(state.getId()),
        m_name(QString::fromStdString(state.getName())),
        m_output(QString::fromStdString(state.getOutput())),
        m_isInitial(state.isInitialState()),
        m_position(200 + (m_id * 100), 200) // Default positioning logic
    {}

    /**
     * @brief Gets the unique identifier of the state.
     * @return The integer ID of the state.
     */
    int id() const { return m_id; }

    /**
     * @brief Gets the name (label) of the state.
     * @return The name of the state as a QString.
     */
    QString name() const { return m_name; }

    /**
     * @brief Gets the output symbol associated with this Moore state.
     * @return The output string.
     */
    QString output() const { return m_output; }

    /**
     * @brief Checks if this state is designated as the initial state.
     * @return True if it's the initial state, false otherwise.
     */
    bool isInitial() const { return m_isInitial; }

    /**
     * @brief Gets the current UI position of the state.
     * @return A QPoint representing the (x, y) coordinates.
     */
    QPoint position() const { return m_position; }

    /**
     * @brief Sets the UI position of the state.
     * Emits positionChanged() if the new position is different.
     * @param pos The new QPoint position.
     */
    void setPosition(const QPoint& pos) {
        if (m_position != pos) {
            m_position = pos;
            emit positionChanged();
        }
    }

signals:
    /**
     * @brief Emitted when the state's UI position changes.
     */
    void positionChanged();

private:
    int m_id;            ///< Unique identifier for the state.
    QString m_name;      ///< Display name or label of the state.
    QString m_output;    ///< Output symbol associated with this state.
    bool m_isInitial;    ///< Flag indicating if this is the automaton's initial state.
    QPoint m_position;   ///< UI coordinates for displaying the state.
};

/**
 * @class VariableModel
 * @brief Represents a variable (name-value pair) used within the automaton, typically in transition conditions.
 *
 * This class provides QML-bindable properties for a variable's name and its string value.
 */
class VariableModel : public QObject
{
    Q_OBJECT
    /** @brief The name of the variable. (Read-only from QML after creation) */
    Q_PROPERTY(QString name READ name CONSTANT) // Or make it writable if needed from QML directly
    /** @brief The string value of the variable. (Read-only from QML after creation) */
    Q_PROPERTY(QString value READ value CONSTANT) // Or make it writable if needed from QML directly

public:
    /**
     * @brief Gets the name of the variable.
     * @return The variable's name as a QString.
     */
    QString name() const { return m_name; } // Made const

    /**
     * @brief Gets the value of the variable.
     * @return The variable's value as a QString.
     */
    QString value() const { return m_value; } // Made const

    /**
     * @brief Sets the name of the variable.
     * @param value The new name for the variable.
     */
    void setName(QString value) { m_name = value; } // Q_PROPERTY should have NOTIFY if QML needs to react

    /**
     * @brief Sets the value of the variable.
     * @param value The new value for the variable.
     */
    void setValue(QString value) { m_value = value; } // Q_PROPERTY should have NOTIFY if QML needs to react

private:
    QString m_name;    ///< The name identifier of the variable.
    QString m_value;   ///< The string representation of the variable's value.
};


/**
 * @class TransitionModel
 * @brief Represents a transition between states in a Moore automaton, adapted for QML.
 *
 * Wraps the core `Transition` data, providing QML-bindable properties for its
 * source and destination states, input trigger, condition, and delay.
 */
class TransitionModel : public QObject {
    Q_OBJECT
    /** @brief The ID of the state from which this transition originates. (Read-only) */
    Q_PROPERTY(int fromState READ fromState CONSTANT)
    /** @brief The ID of the state to which this transition leads. (Read-only) */
    Q_PROPERTY(int toState READ toState CONSTANT)
    /** @brief The input event/symbol that can trigger this transition. (Read-only)
     *  @note This property might be primarily for display or legacy reasons.
     *        The combined logic of event, condition, and delay is often represented differently in UI.
     *        Actual parsing from QML often uses a combined string in `MooreAutomatonModel::updateFromQml`.
     */
    Q_PROPERTY(QString input READ input CONSTANT)
    /** @brief The guard condition (as a string) that must evaluate to true for the transition to occur. (Read-only) */
    Q_PROPERTY(QString condition READ condition CONSTANT)
    /** @brief The delay in milliseconds before this transition is taken, if it's a timed transition. (Read-only) */
    Q_PROPERTY(int delay READ delay CONSTANT)

public:
    /**
     * @brief Default constructor for TransitionModel.
     * Initializes with invalid state IDs and default values.
     * @param parent The parent QObject.
     */
    TransitionModel(QObject* parent = nullptr) : QObject(parent), m_fromState(-1), m_toState(-1), m_delay(0) {}

    /**
     * @brief Constructs a TransitionModel from a core `Transition` object.
     * @param transition The core `Transition` object from the automaton logic.
     * @param parent The parent QObject.
     */
    TransitionModel(const Transition& transition, QObject* parent = nullptr)
        : QObject(parent),
        m_fromState(transition.getFromState()),
        m_toState(transition.getToState()),
        m_input(QString::fromStdString(transition.getInput())),
        m_condition(QString::fromStdString(transition.getCondition())),
        m_delay(transition.getDelay())
    {}

    /**
     * @brief Gets the ID of the source state for this transition.
     * @return The ID of the 'from' state.
     */
    int fromState() const { return m_fromState; }

    /**
     * @brief Gets the ID of the destination state for this transition.
     * @return The ID of the 'to' state.
     */
    int toState() const { return m_toState; }

    /**
     * @brief Gets the input event string associated with this transition.
     * @return The input event string.
     * @note See Q_PROPERTY documentation for `input` regarding its usage.
     */
    QString input() const { return m_input; }

    /**
     * @brief Gets the condition string for this transition.
     * This string is evaluated by the automaton's interpreter.
     * @return The condition string.
     */
    QString condition() const { return m_condition; }

    /**
     * @brief Gets the delay associated with this transition.
     * Applicable for timed transitions (e.g., timeouts).
     * @return The delay in milliseconds.
     */
    int delay() const { return m_delay; }

private:
    int m_fromState;     ///< Identifier of the source state.
    int m_toState;       ///< Identifier of the destination state.
    QString m_input;     ///< Input event string. @note As per original comment, its direct usage in the model might be limited or refactored over time; primarily reflects parsed data.
    QString m_condition; ///< Guard condition string for the transition.
    int m_delay;         ///< Delay in milliseconds for timed transitions.
};

/**
 * @class MooreAutomatonModel
 * @brief Manages the entire Moore automaton (states, transitions, inputs, outputs, variables)
 *        and serves as the primary interface between the C++ backend and the QML frontend.
 *
 * It exposes lists of states, transitions, etc., as QML-bindable properties and provides
 * Q_INVOKABLE methods for actions like saving, loading, and updating the model from QML.
 */
class MooreAutomatonModel : public QObject {
    Q_OBJECT
    /** @brief The name of the automaton. (Read-only from QML after initial load/set) */
    Q_PROPERTY(QString name READ name NOTIFY nameChanged) // Assuming name can change and QML needs to know
    /** @brief The name of the designated start state of the automaton. (Read-only from QML) */
    Q_PROPERTY(QString startStateName READ startStateName NOTIFY startStateNameChanged)
    /** @brief A descriptive comment for the automaton. (Read-only from QML after initial load/set) */
    Q_PROPERTY(QString comment READ comment NOTIFY commentChanged) // Assuming comment can change
    /** @brief A QVariantList of StateModel objects, representing all states in the automaton. (Notifies on change) */
    Q_PROPERTY(QVariantList states READ states NOTIFY statesChanged)
    /** @brief A QVariantList of TransitionModel objects, representing all transitions. (Notifies on change) */
    Q_PROPERTY(QVariantList transitions READ transitions NOTIFY transitionsChanged)
    /** @brief A QVariantList of QStrings, representing the defined input alphabet. (Notifies on change) */
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY inputsChanged)
    /** @brief A QVariantList of VariableModel objects, representing global variables. (Notifies on change) */
    Q_PROPERTY(QVariantList variables READ variables NOTIFY variablesChanged)
    /** @brief A QVariantList of QStrings, representing the defined output alphabet. (Notifies on change) */
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY outputsChanged)

public:
    /**
     * @brief Updates the internal automaton model based on data received from the QML interface.
     * This method is typically called after the user makes changes in the QML UI.
     * It can be invoked from QML.
     * @param statesData A QVariantList of QVariantMaps, each describing a state.
     * @param transitionsData A QVariantList of QVariantMaps, each describing a transition.
     * @param inputsData A QVariantList of QStrings for input symbols.
     * @param outputsData A QVariantList of QStrings for output symbols.
     * @param variablesData A QVariantList of QVariantMaps, each describing a variable.
     * @param startStateName The name (label) of the state designated as the initial state.
     */
    Q_INVOKABLE void updateFromQml(const QVariantList& statesData,
                                   const QVariantList& transitionsData,
                                   const QVariantList& inputsData,
                                   const QVariantList& outputsData,
                                   const QVariantList& variablesData,
                                   const QString startStateName);

    /**
     * @brief Constructs a MooreAutomatonModel.
     * @param parent The parent QObject.
     */
    explicit MooreAutomatonModel(QObject* parent = nullptr);

    /**
     * @brief Gets the name of the automaton.
     * @return The automaton's name as a QString.
     */
    QString name() const { return m_name; }

    /**
     * @brief Gets the name of the automaton's initial state.
     * @return The name of the start state.
     */
    QString startStateName() const { return m_startStateName; }

    /**
     * @brief Gets the descriptive comment associated with the automaton.
     * @return The comment string.
     * @note As per the original comment, its direct usage or update mechanism might be pending full implementation.
     */
    QString comment() const { return m_comment; }

    /**
     * @brief Provides access to the list of states for QML.
     * @return A QVariantList containing StateModel objects.
     */
    QVariantList states() const { return m_statesList; }

    /**
     * @brief Provides access to the list of transitions for QML.
     * @return A QVariantList containing TransitionModel objects.
     */
    QVariantList transitions() const { return m_transitionsList; }

    /**
     * @brief Provides access to the list of input symbols for QML.
     * @return A QVariantList of QStrings representing input symbols.
     */
    QVariantList inputs() const { return m_inputsList; }

    /**
     * @brief Provides access to the list of variables for QML.
     * @return A QVariantList containing VariableModel objects.
     */
    QVariantList variables() const { return m_variablesList; }

    /**
     * @brief Provides access to the list of output symbols for QML.
     * @return A QVariantList of QStrings representing output symbols.
     */
    QVariantList outputs() const { return m_outputsList; }

    /**
     * @brief Loads the model's data from a core `MooreAutomaton` object.
     * This is used to populate the QML model from an existing C++ automaton representation.
     * It can be invoked from QML, e.g., after a programmatic creation or modification of the automaton.
     * @param automaton The `MooreAutomaton` object (from `automat.h`) to load data from.
     */
    Q_INVOKABLE void loadFromCppAutomaton(const MooreAutomaton& automaton);

    /**
     * @brief Sets the name of the automaton.
     * Emits nameChanged signal.
     * @param name The new name for the automaton.
     */
    Q_INVOKABLE void setName(QString name) {
        if (m_name != name) {
            m_name = name;
            emit nameChanged(m_name);
        }
    }
    /**
     * @brief Sets the comment for the automaton.
     * Emits commentChanged signal.
     * @param comment The new comment string.
     */
    Q_INVOKABLE void setComment(QString comment) { // Added for completeness if m_comment is to be modifiable
        if (m_comment != comment) {
            m_comment = comment;
            emit commentChanged(m_comment);
        }
    }


signals:
    /** @brief Emitted when the automaton's name changes. */
    void nameChanged(const QString& newName);
    /** @brief Emitted when the automaton's start state name changes. */
    void startStateNameChanged(const QString& newStartStateName);
    /** @brief Emitted when the automaton's comment changes. */
    void commentChanged(const QString& newComment);
    /** @brief Emitted when the list of states or their properties (excluding position) change. */
    void statesChanged();
    /** @brief Emitted when the list of transitions changes. */
    void transitionsChanged();
    /** @brief Emitted when the list of input symbols changes. */
    void inputsChanged();
    /** @brief Emitted when the list of variables changes. */
    void variablesChanged();
    /** @brief Emitted when the list of output symbols changes. */
    void outputsChanged();

private:
    // These members are populated from the core MooreAutomaton or QML updates.
    QString m_name;                         ///< The name of the automaton.
    QString m_startStateName;               ///< The name (label) of the initial state.
    QString m_comment;                      ///< A descriptive comment for the automaton. @note Original comment indicated potential for refactor/incomplete usage.
    QVariantList m_statesList;              ///< QML-bindable list of StateModel objects.
    QVariantList m_transitionsList;         ///< QML-bindable list of TransitionModel objects.
    QVariantList m_inputsList;              ///< QML-bindable list of input symbol strings.
    QVariantList m_variablesList;           ///< QML-bindable list of VariableModel objects.
    QVariantList m_outputsList;             ///< QML-bindable list of output symbol strings.

    // Internal storage of the model objects.
    QList<StateModel*> m_states;            ///< Master list of StateModel instances.
    QList<TransitionModel*> m_transitions;  ///< Master list of TransitionModel instances.
    QList<VariableModel*> m_variables;      ///< Master list of VariableModel instances.
    QList<QString> m_inputs;                ///< Master list of input symbol strings.
    QList<QString> m_outputs;               ///< Master list of output symbol strings.
};

#endif // AUTOMATMODEL_H