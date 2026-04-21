/**
 * @file automat.h
 * @brief Header file for the MooreAutomaton class and its constituent components,
 *        State and Transition. Defines the structure and interface for representing
 *        and interacting with a Moore finite automaton.
 *
 * @author Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef AUTOMAT_H
#define AUTOMAT_H

#include <vector>
#include <string>
#include <unordered_map>
#include <chrono>    // For std::chrono::steady_clock
#include <stdexcept> // For std::out_of_range

/**
 * @class Transition
 * @brief Represents a transition between two states in a Moore automaton.
 *
 * A transition is defined by its source state, destination state, an optional
 * input symbol that triggers it, a condition that must be met, and an optional
 * delay.
 */
class Transition {
public:
    /**
     * @brief Constructs a Transition object.
     * @param from The ID of the source state.
     * @param to The ID of the destination state.
     * @param input The input symbol (event name) that can trigger this transition.
     *              Can be empty for epsilon or conditional transitions.
     * @param condition A string representing the condition that must evaluate to true
     *                  for this transition to be taken. Can be empty if no condition.
     * @param delay The delay in milliseconds before this transition is taken,
     *              if it's a timed transition (e.g., timeout). Defaults to 0.
     */
    Transition(int from, int to, const std::string& input, const std::string& condition, int delay = 0);

    /**
     * @brief Gets the ID of the source state of this transition.
     * @return The integer ID of the 'from' state.
     */
    int getFromState() const;

    /**
     * @brief Gets the ID of the destination state of this transition.
     * @return The integer ID of the 'to' state.
     */
    int getToState() const;

    /**
     * @brief Gets the input symbol (event name) associated with this transition.
     * @return The input string.
     */
    std::string getInput() const;

    /**
     * @brief Gets the condition string for this transition.
     * @return The condition string.
     */
    std::string getCondition() const;

    /**
     * @brief Gets the delay (in milliseconds) for this transition.
     * @return The delay value.
     */
    int getDelay() const;

private:
    int fromState;          ///< ID of the source state.
    int toState;            ///< ID of the destination state.
    std::string input;      ///< Input symbol (event name).
    std::string condition;  ///< Condition string.
    int delay;              ///< Delay in milliseconds.
};

/**
 * @class State
 * @brief Represents a state in a Moore automaton.
 *
 * Each state has a unique ID, a name (label), an associated output symbol,
 * and a flag indicating if it's the initial state of the automaton.
 */
class State {
public:
    /**
     * @brief Constructs a State object.
     * @param id The unique integer identifier for this state.
     * @param name The human-readable name or label of this state.
     * @param output The output symbol produced when the automaton is in this state.
     * @param isInitial A boolean flag indicating whether this state is the
     *                  initial state of the automaton. Defaults to false.
     */
    State(int id, const std::string& name, const std::string& output, bool isInitial = false);

    /**
     * @brief Gets the unique ID of this state.
     * @return The integer ID.
     */
    int getId() const;

    /**
     * @brief Gets the name (label) of this state.
     * @return The state's name as a string.
     */
    std::string getName() const;

    /**
     * @brief Gets the output symbol associated with this state.
     * @return The output string.
     */
    std::string getOutput() const;

    /**
     * @brief Checks if this state is designated as the initial state.
     * @return True if it is the initial state, false otherwise.
     */
    bool isInitialState() const;

private:
    int id;                 ///< Unique identifier for the state.
    std::string name;       ///< Name or label of the state.
    std::string output;     ///< Output symbol associated with this state.
    bool initialState;      ///< Flag indicating if this is the initial state.
};

/**
 * @class MooreAutomaton
 * @brief Represents a complete Moore finite automaton.
 *
 * This class encapsulates all components of a Moore automaton, including its name,
 * comments, sets of input and output symbols, variables, states, and transitions.
 * It provides methods to build, modify, query, and manage the automaton's
 * structure and execution-related properties.
 */
class MooreAutomaton {
public:
    /**
     * @brief Sets the name of the automaton.
     * @param name The new name for the automaton.
     */
    void setName(const std::string& name);

    /**
     * @brief Sets a descriptive comment for the automaton.
     * @param comment The comment string.
     */
    void setComment(const std::string& comment);

    /**
     * @brief Adds an input symbol to the automaton's input alphabet.
     * @param input The input symbol string to add.
     */
    void addInput(const std::string& input);

    /**
     * @brief Adds an output symbol to the automaton's output alphabet.
     * @param output The output symbol string to add.
     */
    void addOutput(const std::string& output);

    /**
     * @brief Adds a variable (name-value pair) to the automaton.
     * Variables can be used in transition conditions or for other stateful logic.
     * @param name The name of the variable.
     * @param value The string value of the variable.
     */
    void addVariable(const std::string& name, const std::string& value);

    /**
     * @brief Adds a new state to the automaton.
     * @param id The unique integer ID for the new state.
     * @param name The human-readable name of the state.
     * @param output The output symbol associated with this state.
     * @param isInitial If true, this state will be set as the initial state.
     *                  If another state was previously initial, its initial status may be overridden
     *                  or an error might occur, depending on implementation details for handling multiple initial states.
     *                  Defaults to false.
     */
    void addState(int id, const std::string& name, const std::string& output, bool isInitial = false);

    /**
     * @brief Adds a new transition to the automaton.
     * @param from The ID of the source state for this transition.
     * @param to The ID of the destination state for this transition.
     * @param input The input symbol (event name) for the transition.
     * @param condition The condition string for the transition.
     * @param delay The delay in milliseconds for timed transitions. Defaults to 0.
     */
    void addTransition(int from, int to, const std::string& input, const std::string& condition, int delay = 0);

    // Public member variables (consider if getters/setters are more appropriate for encapsulation)
    std::string pathToFile = ""; ///< Path to the file from which this automaton was loaded or to which it might be saved.
    int port = -1;               ///< Network port associated with this automaton instance, if applicable.

    /**
     * @brief Gets the name of the automaton.
     * @return A const reference to the automaton's name string.
     */
    const std::string& getName() const;

    /**
     * @brief Gets the comment associated with the automaton.
     * @return A const reference to the comment string.
     */
    const std::string& getComment() const;

    /**
     * @brief Gets the list of defined input symbols for the automaton.
     * @return A const reference to a vector of input symbol strings.
     */
    const std::vector<std::string>& getInputs() const;

    /**
     * @brief Gets the list of defined output symbols for the automaton.
     * @return A const reference to a vector of output symbol strings.
     */
    const std::vector<std::string>& getOutputs() const;

    /**
     * @brief Gets the map of variables defined in the automaton.
     * @return A const reference to an unordered_map where keys are variable names
     *         and values are their string representations.
     */
    const std::unordered_map<std::string, std::string>& getVariables() const;

    /**
     * @brief Gets the list of states in the automaton.
     * @return A const reference to a vector of State objects.
     */
    const std::vector<State>& getStates() const;

    /**
     * @brief Gets the list of transitions in the automaton.
     * @return A const reference to a vector of Transition objects.
     */
    const std::vector<Transition>& getTransitions() const;

    /**
     * @brief Gets the total number of states in the automaton.
     * @return The count of states.
     */
    int getStateCount() const;

    /**
     * @brief Gets the ID of a state given its name.
     * @param name The name of the state to find.
     * @return The integer ID of the state if found; behavior for not found state
     *         (e.g., throws exception, returns -1) depends on implementation.
     *         (Current implementation likely iterates and returns ID or a sentinel).
     */
    int getStateId(const std::string& name) const;

    /**
     * @brief Gets the integer value of a variable.
     * Assumes the variable's string value can be converted to an integer.
     * @param name The name of the variable.
     * @return The integer value of the variable.
     * @throws std::out_of_range if the variable is not found.
     * @throws std::invalid_argument or std::out_of_range (from `std::stoi`) if conversion fails.
     */
    int getVariableAsInt(const std::string& name) const;

    /**
     * @brief Clears all data from the automaton, resetting it to an empty state.
     * This includes removing all states, transitions, inputs, outputs, variables,
     * and resetting name and comment to default values.
     */
    void clear();

    /**
     * @brief Gets the name of a state given its ID.
     * @param id The ID of the state.
     * @return The name of the state.
     * @throws std::out_of_range if no state with the given ID exists.
     */
    std::string getStateName(int id) const;

    /**
     * @brief Gets the ID of the designated initial state.
     * @return The ID of the initial state, or -1 if no initial state is currently defined.
     */
    int getInitialStateId() const;

    /**
     * @brief Checks if a variable with the given name exists in the automaton's variable map.
     * @param name The name of the variable to check.
     * @return True if a variable with that name exists, false otherwise.
     */
    bool variableExists(const std::string& name) const;

    // --- Execution helpers ---

    /**
     * @brief Checks if a given input symbol name is defined in the automaton's input alphabet.
     * @param name The input symbol name to check.
     * @return True if the input symbol is defined, false otherwise.
     */
    bool isInputDefined(const std::string& name) const;

    /**
     * @brief Gets the value of an input symbol.
     * @note The concept of an "input value" beyond its name might depend on how
     *       inputs are handled (e.g., if inputs carry data).
     *       This might return the input name itself or a related value.
     * @param name The name of the input symbol.
     * @return The "value" associated with the input symbol. Behavior if not found is implementation-defined.
     */
    std::string getInputValue(const std::string& name) const;

    /**
     * @brief Sets or updates the value of a variable.
     * If the variable does not exist, it might be created.
     * @param name The name of the variable to set.
     * @param value The new string value for the variable.
     */
    void setVariable(const std::string& name, const std::string& value);

    /**
     * @brief Sets the value of an output.
     * @note The exact mechanism for "setting an output value" depends on the system's design.
     *       This might update an internal representation or trigger an external action.
     *       Moore automaton outputs are typically associated with states.
     * @param name The name of the output to set.
     * @param value The new value for the output.
     */
    void setOutputValue(const std::string& name, const std::string& value);

    /**
     * @brief Gets the time elapsed (in milliseconds) since the automaton entered its current state.
     * @note If a transition occurs that loops back to the same state (self-loop),
     *       the timer for `elapsed()` is typically *not* reset by such a transition,
     *       unless `updateStateTime()` is explicitly called.
     * @return The elapsed time in milliseconds.
     */
    int elapsed() const;

    /**
     * @brief Resets the timer used for calculating `elapsed()`.
     * This function should be called whenever the automaton transitions to a *new* state
     * (a state different from the current one) to accurately track time spent in the new state.
     */
    void updateStateTime();


private:
    std::string name;                                           ///< Name of the automaton.
    std::string comment;                                        ///< Descriptive comment for the automaton.
    std::vector<std::string> inputs;                            ///< List of defined input symbols.
    std::vector<std::string> outputs;                           ///< List of defined output symbols.
    std::unordered_map<std::string, std::string> variables;     ///< Map of variables (name-value pairs).
    std::vector<State> states;                                  ///< List of states in the automaton.
    std::vector<Transition> transitions;                        ///< List of transitions in the automaton.

    /**
     * @brief Timestamp marking the moment the automaton entered its current state.
     * Used by `elapsed()` and `updateStateTime()` to measure time spent in a state.
     * This should be initialized when the automaton starts or enters its first state,
     * and updated by `updateStateTime()` upon changing to a new state.
     */
    std::chrono::steady_clock::time_point stateStartTime;
};

#endif // AUTOMAT_H