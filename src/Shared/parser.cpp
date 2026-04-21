/**
 * @file parser.cpp
 * @brief Implementation of the static Parser class methods.
 * @author Sofiia Kucherenko (xkucer0v)
 */

#include "parser.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <stdexcept>
#include <iostream> // For std::cerr
#include <algorithm> // For std::find (if used, not strictly necessary for this change)

// Define English Keywords (used for loading and saving)
namespace Keywords {
    const std::string Name = "Name:";
    const std::string Comment = "Comment:";
    const std::string Inputs = "Inputs:";
    const std::string Outputs = "Outputs:";
    const std::string Variables = "Variables:";
    const std::string States = "States:";
    const std::string Transitions = "Transitions:";
}

// Helper function to trim whitespace from both ends of a string
static std::string trim(const std::string& str) {
    const std::string WHITESPACE = " \n\r\t\f\v";
    size_t start = str.find_first_not_of(WHITESPACE);
    if (start == std::string::npos) return ""; // no content
    size_t end = str.find_last_not_of(WHITESPACE);
    return str.substr(start, end - start + 1);
}

// Helper function to add a ParseError
static void addError(std::vector<ParseError>& errors, int line, const std::string& message) {
    errors.push_back({line, message});
}


bool Parser::loadFromFile(const std::string& filename, MooreAutomaton& automaton, std::vector<ParseError>& errors) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        addError(errors, -1, "Could not open file: " + filename);
        return false; // Cannot proceed
    }

    automaton.clear(); // Reset the automaton before loading

    std::string line;
    std::string currentSectionKeyword; // Store the matched keyword
    int lineNumber = 0;
    bool formatValid = true; // Track if any format errors occurred
    int stateCounter = 0;    // To assign unique IDs and track initial state

    std::vector<std::string> seenSections; // Track seen section keywords

    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);

        if (line.empty() || line[0] == '#') continue; // Skip empty lines and comments

        // --- Section Detection ---
        bool isSectionHeader = false;
        // Check if the line matches any known keyword
        if (line == Keywords::Name || line == Keywords::Comment || line == Keywords::Inputs ||
            line == Keywords::Outputs || line == Keywords::Variables || line == Keywords::States ||
            line == Keywords::Transitions)
        {
            isSectionHeader = true;
            bool alreadySeen = false;
            for(const auto& seen : seenSections) { if (seen == line) { alreadySeen = true; break; } }

            if (alreadySeen) {
                addError(errors, lineNumber, "Duplicate section header: " + line);
                formatValid = false; // Treat duplicate sections as format error
            } else {
                seenSections.push_back(line);
            }
            currentSectionKeyword = line;
            continue; // Move to the next line after processing a header
        }

        // --- Content Processing ---
        if (currentSectionKeyword.empty()) {
            // Content appeared before the first section header
            addError(errors, lineNumber, "Unexpected content found before any section header: \"" + line + "\"");
            formatValid = false;
            continue; // Skip this line
        }

        // --- Process data based on the current section ---
        try { // Use try-catch for robustness against potential exceptions
            if (currentSectionKeyword == Keywords::Name) {
                // Name section expects only one line of content after the header
                if (!automaton.getName().empty()) { // If name already set (e.g. previous line)
                    addError(errors, lineNumber, "Warning: Multiple lines found in Name section. Using last one: \"" + line + "\"");
                }
                automaton.setName(line);

            } else if (currentSectionKeyword == Keywords::Comment) {
                // Allow multiple lines, append them
                automaton.setComment(automaton.getComment() + (automaton.getComment().empty() ? "" : "\n") + line);

            } else if (currentSectionKeyword == Keywords::Inputs) {
                // Check for duplicate input manually using getInputs()
                bool found = false;
                for (const auto& existingInput : automaton.getInputs()) {
                    if (existingInput == line) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    addError(errors, lineNumber, "Duplicate input defined: " + line);
                    formatValid = false;
                } else {
                    automaton.addInput(line);
                }

            } else if (currentSectionKeyword == Keywords::Outputs) {
                // Ensure 'line' contains the output name, e.g., "out"
                std::cout << "PARSER: Processing Output line: " << line << std::endl; // Add this log
                bool found = false;
                const auto& existingOutputs = automaton.getOutputs(); // Get current list
                for(const auto& existing : existingOutputs) {
                    if (existing == line) {
                        found = true;
                        break;
                    }
                }
                if(found) {
                    addError(errors, lineNumber, "Duplicate output defined: " + line);
                    formatValid = false;
                } else {
                    automaton.addOutput(line); // This calls MooreAutomaton::addOutput
                }

            } else if (currentSectionKeyword == Keywords::Variables) {
                std::regex varRegex(R"(^\s*(\w+)\s+(\w+)\s*=\s*(.*?)\s*;?\s*$)"); 
                std::smatch match;
                if (std::regex_match(line, match, varRegex)) {
                    std::string name = match[2];
                    std::string value = trim(match[3]);

                    if (name.empty()) {
                        addError(errors, lineNumber, "Variable name cannot be empty.");
                        formatValid = false;
                        continue;
                    }

                    if (automaton.variableExists(name)) { 
                        addError(errors, lineNumber, "Warning: Duplicate variable definition overrides previous value: " + name);
                    }
                    automaton.addVariable(name, value); 

                } else {
                    addError(errors, lineNumber, "Malformed variable definition: \"" + line + "\" (Expected 'type name = value;')");
                    formatValid = false;
                }

            } else if (currentSectionKeyword == Keywords::States) {
                std::regex stateRegex(R"(^(\w+)\s*:\s*\{\s*(.*?)\s*\}\s*$)");
                std::smatch match;
                if (std::regex_match(line, match, stateRegex)) {
                    std::string stateName = match[1];
                    std::string action_script = match[2]; 
                    bool isInitial = (stateCounter == 0); 

                    if (automaton.getStateId(stateName) >= 0) {
                        addError(errors, lineNumber, "Duplicate state name defined: " + stateName);
                        formatValid = false;
                        continue; 
                    }

                    automaton.addState(stateCounter, stateName, action_script, isInitial);
                    stateCounter++;

                } else {
                    addError(errors, lineNumber, "Malformed state definition: \"" + line + "\" (Expected 'NAME : { action }')");
                    formatValid = false;
                }

            } else if (currentSectionKeyword == Keywords::Transitions) {
                std::regex transRegex(R"(^(\w+)\s*-->\s*(\w+)\s*:\s*(.*))");
                std::smatch match;
                if (std::regex_match(line, match, transRegex)) {
                    std::string fromName = match[1];
                    std::string toName = match[2];
                    // std::string rest = trim(match[3]);
                    std::string details_str_from_regex = trim(match[3]); // This is the 'details' part

                    int fromId = automaton.getStateId(fromName);
                    int toId = automaton.getStateId(toName);

                    if (fromId < 0) {
                        addError(errors, lineNumber, "Source state not found in transition: " + fromName);
                        formatValid = false;
                        continue;
                    }
                    if (toId < 0) {
                        addError(errors, lineNumber, "Target state not found in transition: " + toName);
                        formatValid = false;
                        continue;
                    }

                 // --- NEW ROBUST PARSING FOR TRANSITION DETAILS ---
                    std::string inputEvent_parsed, conditionScript_parsed;
                    int delayValue_parsed = 0;
                    std::string details_to_parse = details_str_from_regex; // Use a working copy

                    std::cout << "PARSER TRACE: Line " << lineNumber << ": Full transition details part: \""<< details_to_parse << "\"" << std::endl;

                    // 1. Extract [condition] if present
                    size_t cond_start_idx = details_to_parse.find('[');
                    size_t cond_end_idx = details_to_parse.find(']');
                    if (cond_start_idx != std::string::npos && cond_end_idx != std::string::npos && cond_end_idx > cond_start_idx) {
                        conditionScript_parsed = trim(details_to_parse.substr(cond_start_idx + 1, cond_end_idx - cond_start_idx - 1));
                        details_to_parse.erase(cond_start_idx, cond_end_idx - cond_start_idx + 1);
                        details_to_parse = trim(details_to_parse); // Re-trim after removal
                        std::cout << "PARSER TRACE: Extracted Condition: \""<< conditionScript_parsed << "\", Remaining details: \"" << details_to_parse << "\"" << std::endl;
                    }

                    // 2. Extract @delay if present
                    size_t delay_at_idx = details_to_parse.find('@');
                    if (delay_at_idx != std::string::npos) {
                        std::string delay_spec_str = trim(details_to_parse.substr(delay_at_idx + 1));
                        // Remove the delay part from details_to_parse by taking substring before '@'
                        details_to_parse = trim(details_to_parse.substr(0, delay_at_idx));
                        std::cout << "PARSER TRACE: Extracted Delay Spec: \""<< delay_spec_str << "\", Remaining details: \"" << details_to_parse << "\"" << std::endl;

                        try {
                            size_t processedChars = 0;
                            delayValue_parsed = std::stoi(delay_spec_str, &processedChars);
                            if (processedChars != delay_spec_str.length()) { // Not fully a number, try as variable
                                if (automaton.variableExists(delay_spec_str)) {
                                    delayValue_parsed = automaton.getVariableAsInt(delay_spec_str);
                                    if (delayValue_parsed < 0) { 
                                        addError(errors, lineNumber, "Delay variable '" + delay_spec_str + "' resolved to negative ("+ std::to_string(delayValue_parsed) +"). Delay set to 0."); 
                                        delayValue_parsed = 0; 
                                    }
                                } else {
                                    addError(errors, lineNumber, "Delay variable '" + delay_spec_str + "' not found. Delay set to 0."); 
                                    delayValue_parsed = 0;
                                }
                            } else if (delayValue_parsed < 0) { // Was a number but negative
                                 addError(errors, lineNumber, "Negative delay value (" + delay_spec_str + ") specified. Delay set to 0."); 
                                 delayValue_parsed = 0; 
                            }
                        } catch (const std::invalid_argument&) { // stoi failed, try as variable
                            if (automaton.variableExists(delay_spec_str)) {
                                delayValue_parsed = automaton.getVariableAsInt(delay_spec_str);
                                 if (delayValue_parsed < 0) { 
                                    addError(errors, lineNumber, "Delay variable '" + delay_spec_str + "' resolved to negative ("+ std::to_string(delayValue_parsed) +"). Delay set to 0."); 
                                    delayValue_parsed = 0; 
                                }
                            } else {
                                addError(errors, lineNumber, "Delay specification '" + delay_spec_str + "' is not a number and variable not found. Delay set to 0."); 
                                delayValue_parsed = 0;
                            }
                        } catch (const std::out_of_range&) {
                            addError(errors, lineNumber, "Delay value '" + delay_spec_str + "' out of range. Delay set to 0.");
                            delayValue_parsed = 0;
                        }
                        std::cout << "PARSER TRACE: Parsed Delay Value: " << delayValue_parsed << std::endl;
                    }
                    
                    // 3. Whatever is left in details_to_parse is the inputEvent
                    inputEvent_parsed = trim(details_to_parse); 
                    std::cout << "PARSER TRACE: Final Input Event: \""<< inputEvent_parsed << "\"" << std::endl;

                    // --- END OF NEW ROBUST PARSING ---
                    
                    // This is the critical debug line you requested
                    std::cout << "PARSER DEBUG (Transition): Line " << lineNumber << ": From='" << fromName << "', To='" << toName 
                              << "', InputEventParsed='" << inputEvent_parsed 
                              << "', ConditionParsed='" << conditionScript_parsed 
                              << "', DelayParsed=" << delayValue_parsed << std::endl;
                    
                    automaton.addTransition(fromId, toId, inputEvent_parsed, conditionScript_parsed, delayValue_parsed);

                } else { 
                    addError(errors, lineNumber, "Malformed transition line: \"" + line + "\" (Expected 'FROM --> TO : details')");
                    formatValid = false;
                }
            } 
        } catch (const std::exception& e) {
            addError(errors, lineNumber, "Runtime Exception during processing line: " + std::string(e.what()));
            formatValid = false; 
        } catch (...) {
            addError(errors, lineNumber, "Unknown exception during processing line.");
            formatValid = false;
        }
    } 

    bool nameSectionFound = false;
    bool statesSectionFound = false;
    for(const auto& seen : seenSections) {
        if(seen == Keywords::Name) nameSectionFound = true;
        if(seen == Keywords::States) statesSectionFound = true;
    }
    if (!nameSectionFound) {
        addError(errors, -1, "Mandatory section missing: " + Keywords::Name);
        formatValid = false;
    }
    if (!statesSectionFound) {
        addError(errors, -1, "Mandatory section missing: " + Keywords::States);
        formatValid = false;
    } else if (automaton.getStateCount() == 0) {
        addError(errors, -1, "States section found, but no valid states could be parsed.");
        formatValid = false;
    }

    if (automaton.getStateCount() > 0 && automaton.getInitialStateId() < 0) {
        addError(errors, -1, "Internal Warning: Automaton has states but no initial state identified.");
    }
    return formatValid && nameSectionFound && statesSectionFound && automaton.getStateCount() > 0;
}


bool Parser::saveToFile(const std::string& filename, const MooreAutomaton& automaton) {
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cerr << "Error: Could not open file for writing: " << filename << std::endl;
        return false;
    }

    out << Keywords::Name << "\n" << automaton.getName() << "\n\n";
    out << Keywords::Comment << "\n" << automaton.getComment() << "\n\n";

    out << Keywords::Inputs << "\n";
    for (const auto& input : automaton.getInputs()) { out << input << "\n"; }
    out << "\n";

    out << Keywords::Outputs << "\n";
    for (const auto& output : automaton.getOutputs()) { out << output << "\n"; }
    out << "\n";

    out << Keywords::Variables << "\n";
    #if __cplusplus >= 201703L
        for (const auto& [name, value] : automaton.getVariables()) {
            out << "int " << name << " = " << value << ";\n";
        }
    #else
        const auto& vars = automaton.getVariables();
        for (auto const& pair : vars) {
            const std::string& name = pair.first;
            const std::string& value = pair.second;
            out << "int " << name << " = " << value << ";\n";
        }
    #endif
    out << "\n";

    // --- States Section: Print initial state first ---
    out << Keywords::States << "\n";
    int initialId = automaton.getInitialStateId();
    std::string initialName; 
    bool initial_state_printed_successfully = false;

    if (initialId != -1) { // An initial state is designated
        try {
            initialName = automaton.getStateName(initialId); 
            bool found_initial_in_list = false;
            for (const auto& state : automaton.getStates()) { 
                if (state.getName() == initialName) {
                    out << state.getName() << " : { " << state.getOutput() << " }\n";
                    initial_state_printed_successfully = true; 
                    found_initial_in_list = true;
                    break; 
                }
            }
            if (!found_initial_in_list && automaton.getStateCount() > 0) {
                std::cerr << "Warning: Initial state (ID: " << initialId << ", Name: '" << initialName
                        << "') was designated, but no such state object found in the automaton's list of states. "
                        << "It will not be printed first, and might be missing from output if not in list." << std::endl;
            }
        } catch (const std::out_of_range& oor) {
            std::cerr << "Warning: Could not retrieve name for initial state ID " << initialId
                    << " (" << oor.what() << "). States will be printed in default order." << std::endl;
        }
    }

    // Print all other states (or all states if the initial state wasn't successfully printed first)
    for (const auto& state : automaton.getStates()) {
        if (initial_state_printed_successfully && state.getName() == initialName) {
            continue; // Skip this state if it's the initial one and was already printed
        }
        out << state.getName() << " : { " << state.getOutput() << " }\n";
    }
    out << "\n";
    // --- End of States Section ---

    out << Keywords::Transitions << "\n";
    for (const auto& t : automaton.getTransitions()) {
        try {
            std::string from = automaton.getStateName(t.getFromState());
            std::string to = automaton.getStateName(t.getToState());
            std::string input = t.getInput();
            std::string cond = t.getCondition();
            int delayValue = t.getDelay();

            out << from << " --> " << to << " :";
            if (!input.empty()) { out << " " << input; }
            if (!cond.empty()) { out << " [ " << cond << " ]"; }
            if (delayValue > 0) { out << " @ " << delayValue; }
            out << "\n";
        } catch (const std::out_of_range& oor) {
            std::cerr << "Error saving transition: State ID not found (" << oor.what() << "). Transition: "
                    << t.getFromState() << " -> " << t.getToState() << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Warning: Exception during saving transition "
                    << t.getFromState() << " -> " << t.getToState() << ": " << e.what() << std::endl;
        } catch (...) {
            std::cerr << "Warning: Unknown exception during saving transition "
                    << t.getFromState() << " -> " << t.getToState() << std::endl;
        }
    }

    out.close();
    return out.good();
}