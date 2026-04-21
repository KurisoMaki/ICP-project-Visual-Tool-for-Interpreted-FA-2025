/**
 * @file automat.cpp
 * @brief Implementation of the MooreAutomaton class and its components.
 *
 * @author Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "automat.h"       // Header file for MooreAutomaton, State, Transition
#include <algorithm>       // For std::find (used in isInputDefined - though maybe not needed now)
#include <stdexcept>       // For std::out_of_range, std::invalid_argument
#include <string>          // For std::stoi, std::to_string
#include <iostream>

// -------------------------------------
// Implementation of Transition Class
// -------------------------------------
Transition::Transition(int from, int to, const std::string& event_input, const std::string& condition_str, int delay_val)
    : fromState(from), 
      toState(to), 
      input(event_input),         
      condition(condition_str), 
      delay(delay_val) 
{
     // Add a log here temporarily to confirm:
     std::cout << "Transition CONSTRUCTOR: from=" << from << ", to=" << to 
               << ", event_input='" << event_input << "'" 
               << ", condition='" << condition_str << "', delay=" << delay_val << std::endl;
}

int Transition::getFromState() const {
    return fromState;
}

int Transition::getToState() const {
    return toState;
}

std::string Transition::getInput() const {
    return input;
}

std::string Transition::getCondition() const {
    return condition;
}

int Transition::getDelay() const {
    return delay;
}

// -------------------------------------
// Implementation of State Class
// -------------------------------------
State::State(int id, const std::string& name, const std::string& output, bool isInitial)
    : id(id), name(name), output(output), initialState(isInitial) {}

int State::getId() const {
    return id;
}

std::string State::getName() const {
    return name;
}

std::string State::getOutput() const {
    // This returns the action script associated with the state
    return output;
}

bool State::isInitialState() const {
    return initialState;
}

// -------------------------------------
// Implementation of MooreAutomaton Class
// -------------------------------------

// --- Setters and Adders ---

void MooreAutomaton::setName(const std::string& automatonName) {
    name = automatonName;
}

void MooreAutomaton::setComment(const std::string& automatonComment) {
    comment = automatonComment;
}

void MooreAutomaton::addInput(const std::string& inputName) {
    // Optional: Check for duplicates before adding if desired
    // if (std::find(inputs.begin(), inputs.end(), inputName) == inputs.end()) {
        inputs.push_back(inputName);
    // }
}

void MooreAutomaton::addOutput(const std::string& outputName) {
    // Optional: Check for duplicates before adding if desired
    bool found = false;
    for (const auto& out : outputs) { // Check against the member 'outputs'
        if (out == outputName) {
            found = true;
            break;
        }
    }
    if (!found) {
        outputs.push_back(outputName); // Add to the member 'outputs'
        // DETAILED LOG FOR ADDING
        std::cout << "MooreAutomaton::addOutput: ADDED output '" << outputName 
                  << "'. Current total outputs: " << outputs.size() << std::endl;
        for(size_t i=0; i < outputs.size(); ++i) {
            std::cout << "  Output[" << i << "]: " << outputs[i] << std::endl;
        }
    } else {
        std::cout << "MooreAutomaton::addOutput: Output '" << outputName << "' already exists. Not adding." << std::endl;
    }
}

void MooreAutomaton::addVariable(const std::string& varName, const std::string& value) {
    // This will add a new variable or update the value if it already exists.
    variables[varName] = value;
}

void MooreAutomaton::addState(int id, const std::string& stateName, const std::string& actionScript, bool isInitial) {
    // Optional: Check if ID or name already exists if necessary
    states.emplace_back(id, stateName, actionScript, isInitial);
    // If this is the first state added, or explicitly marked as initial, reset timer?
    // if(isInitial || states.size() == 1) {
    //     updateStateTime(); // Initialize timer when the first/initial state is added
    // }
}
void MooreAutomaton::addTransition(int from, int to, const std::string& inputEvent, const std::string& conditionScript, int delayValue) {
    std::cout << "MooreAutomaton::addTransition: Adding: fromID=" << from << ", toID=" << to
              << ", inputEvent='" << inputEvent << "'" // Check this value
              << ", condition='" << conditionScript << "', delay=" << delayValue << std::endl;
    transitions.emplace_back(from, to, inputEvent, conditionScript, delayValue);
}
// --- Getters ---

const std::string& MooreAutomaton::getName() const {
    return name;
}

const std::string& MooreAutomaton::getComment() const {
    return comment;
}

const std::vector<std::string>& MooreAutomaton::getInputs() const {
    return inputs;
}

const std::vector<std::string>& MooreAutomaton::getOutputs() const {
    // DETAILED LOG FOR GETTING
    std::cout << "MooreAutomaton::getOutputs() CALLED. Returning " << outputs.size() << " output names:" << std::endl;
    for(const auto& o_name : outputs) { // Iterate through the member 'outputs'
        std::cout << "  - Output name in list: '" << o_name << "'" << std::endl;
    }
    return outputs; // Return the member 'outputs'
}

const std::unordered_map<std::string, std::string>& MooreAutomaton::getVariables() const {
    return variables;
}

const std::vector<State>& MooreAutomaton::getStates() const {
    // Consider returning a const reference if states should not be modified externally via this getter
    return states;
}

const std::vector<Transition>& MooreAutomaton::getTransitions() const {
    // Consider returning a const reference
    return transitions;
}

// --- Utility Methods ---

/**
 * @brief Returns the number of states in the automaton.
 */
int MooreAutomaton::getStateCount() const {
    return static_cast<int>(states.size());
}

/**
 * @brief Returns the ID of a state by its name. Returns -1 if not found.
 */
int MooreAutomaton::getStateId(const std::string& stateName) const {
    for (const auto& state : states) {
        if (state.getName() == stateName) {
            return state.getId();
        }
    }
    return -1; // State not found
}

/**
 * @brief Returns the value of a variable as an integer. Returns 0 on error.
 */
int MooreAutomaton::getVariableAsInt(const std::string& name) const {
    auto it = variables.find(name);
    if (it != variables.end()) {
        try {
            // Prevent stoi from crashing on empty string
            if (it->second.empty()) {
                return 0;
            }
            return std::stoi(it->second);
        } catch (const std::invalid_argument& ia) {
            // Log error? std::cerr << "Warning: Cannot convert variable '" << name << "' value '" << it->second << "' to int." << std::endl;
            return 0; // Conversion failed
        } catch (const std::out_of_range& oor) {
            // Log error? std::cerr << "Warning: Variable '" << name << "' value '" << it->second << "' out of range for int." << std::endl;
            return 0; // Value out of range for int
        }
    }
    return 0; // Variable not found
}


// --- IMPLEMENTATIONS OF NEW METHODS (Added for Parser) ---

/**
 * @brief Clears all data from the automaton, resetting it to an empty state.
 */
void MooreAutomaton::clear() {
    name.clear();
    comment.clear();
    inputs.clear();
    outputs.clear();
    variables.clear();
    states.clear();
    transitions.clear();
    // Reset the start time to the current time when clearing
    stateStartTime = std::chrono::steady_clock::now();
}

/**
 * @brief Gets the name of a state given its ID.
 * @throws std::out_of_range if the state ID is not found.
 */
std::string MooreAutomaton::getStateName(int id) const {
    // Assumes state IDs might not perfectly match vector indices.
    for (const auto& state : states) {
        if (state.getId() == id) {
            return state.getName();
        }
    }
    // If execution reaches here, the ID was not found.
    throw std::out_of_range("State ID " + std::to_string(id) + " not found in automaton states.");
}

/**
 * @brief Gets the ID of the designated initial state. Returns -1 if none found.
 */
int MooreAutomaton::getInitialStateId() const {
    for (const auto& state : states) {
        if (state.isInitialState()) {
            return state.getId();
        }
    }
    // If no state is explicitly marked, should we assume the first one (ID 0)?
    // The parser currently assumes the first *listed* is initial.
    // Let's stick to finding the explicitly marked one for this function.
    return -1; // No initial state found
}

/**
 * @brief Checks if a variable with the given name exists.
 */
bool MooreAutomaton::variableExists(const std::string& name) const {
    return variables.count(name) > 0;
}


// Execution helpers

// if {defined("set_to")}
bool MooreAutomaton::isInputDefined(const std::string& name) const {
    return std::find(inputs.begin(), inputs.end(), name) != inputs.end();
}

// atoi(valueof("set_to")
std::string MooreAutomaton::getInputValue(const std::string& name) const {
    auto it = variables.find(name);
    return it != variables.end() ? it->second : "";
}

// timeout = atoi(valueof("set_to"))
void MooreAutomaton::setVariable(const std::string& name, const std::string& value) {
    variables[name] = value;
}

// output("out", 0)
void MooreAutomaton::setOutputValue(const std::string& name, const std::string& value) {
    if (std::find(outputs.begin(), outputs.end(), name) != outputs.end()) {
        variables[name] = value;  // or separate output storage if needed
    }
}

// if {defined("set_to")} { timeout = atoi(valueof("set_to")) }; output("out", 0); output("rt", 0);
// =
// if (isInputDefined("set_to")) {
//     setVariable("timeout", getInputValue("set_to"));
// }
// setOutputValue("out", "0");
// setOutputValue("rt", "0");

void MooreAutomaton::updateStateTime() {
    stateStartTime = std::chrono::steady_clock::now();
}

int MooreAutomaton::elapsed() const {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - stateStartTime).count();
}
