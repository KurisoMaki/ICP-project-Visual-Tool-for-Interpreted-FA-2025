/**
 * @file Interpret.cpp
 * @brief Implements the Interpret class for interpreting Moore automata. 
 * @author Tomáš Boudný (xboudn05), Sofiia Kucherenko (xkucer0v)
 */

#include "Interpret.h"
#include <fstream> // For RunDetached log file

// -------------------------------------
// Implementation of Interpret Class.
// -------------------------------------
Interpret::Interpret(MooreAutomaton* automat_ptr) :
    automat(automat_ptr),
    transitions(automat_ptr->getTransitions()),
    states(automat_ptr->getStates()),
    communicationManager(nullptr) // Initialize to nullptr
{
    std::cout << "Interpret CONSTRUCTOR (PID " << getpid() << "): Entry" << std::endl;
    if (!automat) {
        std::cerr << "Interpret CONSTRUCTOR: automat_ptr is NULL!" << std::endl;
        return;
    }
    std::cout << "Interpret CONSTRUCTOR: Passed automat_ptr has " << automat->getOutputs().size() << " outputs." << std::endl;
    if (!automat->getOutputs().empty()) {
        std::cout << "Interpret CONSTRUCTOR: First output in passed automat_ptr: " << automat->getOutputs()[0] << std::endl;
    }

	std::cout << "Interpret CONSTRUCTOR (PID " << getpid() << "): Entry" << std::endl;
    if (states.empty()) {
		std::cerr << "Interpret CONSTRUCTOR: The automaton does not contain any states. Cannot initialize." << std::endl;
		return;
	}
    std::cout << "Interpret CONSTRUCTOR: Automaton has " << states.size() << " states." << std::endl;

	currentState = nullptr;
	for (const State& state_obj : states) { // Renamed loop variable
        std::cout << "Interpret CONSTRUCTOR: Checking state '" << state_obj.getName() << "' (ID: " << state_obj.getId() << ") for initial." << std::endl;
		if (state_obj.isInitialState()) {
			currentState = &state_obj;
            std::cout << "Interpret CONSTRUCTOR: Initial state found: '" << currentState->getName() << "'" << std::endl;
			break;
		}
	}

	if (!currentState) { 
        if (!states.empty()) {
            currentState = &states[0]; 
            std::cerr << "Interpret CONSTRUCTOR: No explicit initial state. Defaulting to first state: '" << currentState->getName() << "'" << std::endl;
        } else {
            std::cerr << "Interpret CONSTRUCTOR: CRITICAL - No states available and no initial state found!" << std::endl;
            return;
        }
	}

    simulationStartTime = std::chrono::steady_clock::now();

   	std::cout << "Interpret CONSTRUCTOR (PID " << getpid() << "): Exiting. communicationManager is " 
              << (communicationManager ? "set" : "NULL") << std::endl;
}

Interpret::~Interpret() {
    std::cout << "Interpret DESTRUCTOR: Entry" << std::endl;
    exitRequested = true; // Signal threads to stop
    cv.notify_all();      // Wake up main loop if waiting

    if (inputReceiveThread.joinable()) {
        std::cout << "Interpret DESTRUCTOR: Joining inputReceiveThread..." << std::endl;
        inputReceiveThread.join();
        std::cout << "Interpret DESTRUCTOR: inputReceiveThread joined." << std::endl;
    }
    if (communicationManager) {
        std::cout << "Interpret DESTRUCTOR: Shutting down and deleting communicationManager." << std::endl;
        communicationManager->Shutdown();
        delete communicationManager;
        communicationManager = nullptr;
    }
    std::cout << "Interpret DESTRUCTOR: Exiting" << std::endl;
}

int Interpret::RunChildProcess(int port) {
    std::cout << "Interpret::Run - Child process (PID " << getpid() << "): Attempting to start for port: " << port << std::endl;
    if (!automat || states.empty()) { // Check automat pointer too
        std::cerr << "Interpret::Run - Child process: Automaton invalid or has no states. Exiting." << std::endl;
        return 1;
    }
    std::cout << "Interpret::Run - Child process: INTERPRET will listen ON " << port << std::endl;

    if (communicationManager == nullptr) { // It should be null when child starts Run
        communicationManager = new AutomatonCommunicationManager();
        std::cout << "Interpret::Run - Child (PID " << getpid() << "): AutomatonCommunicationManager NEWLY INSTANTIATED for port " << port << std::endl;
    } else {
        std::cerr << "Interpret::Run - Child (PID " << getpid() << "): WARNING - communicationManager already existed. This is unexpected in RunDetached flow." << std::endl;
    }
	
    try {
        communicationManager->StartListening(port);
        std::cout << "Interpret::Run - Child process: AutomatonCommunicationManager::StartListening called successfully for port " << port << std::endl;
    } catch (const CommunicationException& e) {
        std::cerr << "Interpret::Run - Child process: CommunicationException during StartListening on port " << port << ". Error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Interpret::Run - Child process: std::exception during StartListening on port " << port << ". Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Interpret::Run - Child process: Unknown exception during StartListening on port " << port << std::endl;
        return 1;
    }

    inputReceiveThread = std::thread(&Interpret::ReceiveMessageLoop, this);
    std::cout << "Interpret::Run - Child process: Input-receiving thread (ReceiveMessageLoop) started." << std::endl;

    if (currentState) {
        std::cout << "Interpret::Run - Child process: Checking for initial timeout from state '" << currentState->getName() << "'" << std::endl;
        for (const Transition& t : transitions) {
            if (t.getFromState() == currentState->getId() && t.getInput().empty() && t.getDelay() > 0) {
                scheduledTimeoutTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(t.getDelay());
                timeoutScheduled = true;
                std::cout << "Interpret::Run - Child process: Initial timeout scheduled for " << t.getDelay() << "ms (for transition to state ID " << t.getToState() << ")." << std::endl;
                break;
            }
        }
    }

    std::cout << "Interpret::Run - Child process: Main loop starting." << std::endl;
    while (!exitRequested) {
        bool processInputNow = false;
        {
            // std::unique_lock<std::mutex> lock(mtx);
            std::unique_lock<std::recursive_mutex> lock(mtx);
            if (cv.wait_for(lock, std::chrono::milliseconds(50), [&]{ return newInputAvailable || exitRequested; })) {
                if (newInputAvailable) {
                    std::cout << "Interpret::Run - Main Loop: Woke up by CV, newInputAvailable is TRUE." << std::endl;
                    processInputNow = true;
                    newInputAvailable = false; // Consume the flag
                } else if (exitRequested) {
                    std::cout << "Interpret::Run - Main Loop: Woke up by CV for exitRequested." << std::endl;
                    break; 
                }
            }
            // Else: cv.wait_for timed out, proceed to Step for timeouts.
        } 

        if (exitRequested) {
             std::cout << "Interpret::Run - Main Loop: exitRequested detected after lock release." << std::endl;
             break;
        }

        if (processInputNow) {
             std::cout << "Interpret::Run - Main Loop: Calling Step() to process newly available input." << std::endl;
        } else {
            // std::cout << "Interpret::Run - Main Loop: Calling Step() for timeouts / periodic check." << std::endl;
        }
        Step(); // Call Step to process new input (if processInputNow true) or check timeouts
    }
    std::cout << "Interpret::Run - Child process: Main loop exited." << std::endl;

    if (inputReceiveThread.joinable()) {
        std::cout << "Interpret::Run - Child process: Joining inputReceiveThread..." << std::endl;
        inputReceiveThread.join();
        std::cout << "Interpret::Run - Child process: inputReceiveThread joined." << std::endl;
    }

    if (communicationManager) { // Should still exist unless error during StartListening
        communicationManager->Shutdown();
        // delete communicationManager; // Deletion is handled in Interpret destructor
        // communicationManager = nullptr;
    }
	std::cout << "Interpret::Run - Child process: Exiting." << std::endl;
	return 0;
}

void Interpret::RunDetached(int port) {
    pid_t pid = fork();
    if (pid < 0) {
        std::cerr << "Parent (PID " << getpid() << "): Fork failed for port " << port << ". errno: " << errno << std::endl;
        return;
    }
    if (pid > 0) { 
        std::cout << "Parent (PID " << getpid() << "): Forked child process " << pid << " for automaton on port " << port << std::endl;
        return;
    }

    if (setsid() < 0) {
        int err_fd = open("interpret_child_setsid_error.log", O_WRONLY | O_CREAT | O_APPEND, 0666);
        if (err_fd != -1) {
            std::string errMsg = "Child (port " + std::to_string(port) + ", PID " + std::to_string(getpid()) + "): setsid() failed. errno: " + std::to_string(errno) + "\n";
            write(err_fd, errMsg.c_str(), errMsg.length());
            close(err_fd);
        }
        exit(EXIT_FAILURE);
    }

    std::string out_log_file = "interpret_child_" + std::to_string(port) + "_stdout.log";
    std::string err_log_file = "interpret_child_" + std::to_string(port) + "_stderr.log";
    int fd_out = open(out_log_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    int fd_err = open(err_log_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);

    close(STDIN_FILENO);
    if (fd_out != -1) { dup2(fd_out, STDOUT_FILENO); close(fd_out); }
    if (fd_err != -1) { dup2(fd_err, STDERR_FILENO); close(fd_err); }

    std::cout << "Child process (PID " << getpid() << ") starting for automaton on port " << port << "." << std::endl;
    std::cerr << "Child process (PID " << getpid() << ") stderr logging started for port " << port << "." << std::endl;


    int run_status = this->RunChildProcess(port); // 'this' now refers to the child's Interpret object

    std::cout << "Child process (PID " << getpid() << ") for port " << port << " finished with status " << run_status << "." << std::endl;
    exit(run_status == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}

void Interpret::Step() {
	// std::lock_guard<std::mutex> lock(mtx); 
    std::lock_guard<std::recursive_mutex> lock(mtx);

	if (!currentState) {
        std::cout << "Step: No current state. Returning." << std::endl;
        return;
    }
    std::cout << "-------- Interpret::Step() - Current State: '" << currentState->getName() << "' --------" << std::endl;
    std::cout << "Step: Last input event considered was for port: '" << lastInput << "'" << std::endl;
    if (automat->isInputDefined("in")) { 
        std::cout << "Step: Automaton variable 'in' current value: '" << automat->getInputValue("in") << "'" << std::endl;
    } else {
        std::cout << "Step: Automaton input 'in' is not defined." << std::endl;
    }

	auto now = std::chrono::steady_clock::now();
    bool transitionTakenThisStep = false;

    // 1. Timeout transition.
    std::cout << "Step: Checking for timeout transitions. timeoutScheduled = " << (timeoutScheduled ? "true" : "false") << std::endl;
	if (timeoutScheduled && now >= scheduledTimeoutTime) {
        std::cout << "Step: Timeout has occurred (now >= scheduledTimeoutTime)." << std::endl;
		for (const Transition& t : transitions) {
            if (t.getFromState() == currentState->getId() && t.getInput().empty() && t.getDelay() > 0) {
                std::cout << "Step: Found potential timeout transition from '" << currentState->getName() 
                          << "' to '" << automat->getStateName(t.getToState()) << "' with condition '[" << t.getCondition() << "']'." << std::endl;
                if (!ConditionEvaluator::evaluateCondition(t.getCondition(), automat)) {
                    std::cout << "Step: Timeout transition condition [" << t.getCondition() << "] is FALSE." << std::endl;
                    continue; 
                }
                std::cout << "Step: Timeout transition condition [" << t.getCondition() << "] is TRUE (or empty)." << std::endl;
                std::cout << "Step: Performing TIMEOUT transition to state '" << automat->getStateName(t.getToState()) << "'." << std::endl;
				for (const State& s_target : states) { 
					if (s_target.getId() == t.getToState()) {
						currentState = &s_target;
						automat->updateStateTime();
						timeoutScheduled = false; 
                        std::cout << "Step: NEW current state after timeout: '" << currentState->getName() << "'" << std::endl;
						DoAction(currentState->getOutput());
						SendMessage(); 

						for (const Transition& t2 : transitions) {
							if (t2.getFromState() == currentState->getId() && t2.getInput().empty() && t2.getDelay() > 0) {
								scheduledTimeoutTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(t2.getDelay());
								timeoutScheduled = true;
                                std::cout << "Step: Scheduled new timeout from state '" << currentState->getName() << "' for " << t2.getDelay() << "ms." << std::endl;
								break;
							}
						}
                        transitionTakenThisStep = true;
						goto end_step_processing_label; 
					}
				}
			}
		}
        if (!transitionTakenThisStep) {
             std::cout << "Step: Timeout occurred, but no valid/conditional timeout transition taken. Resetting timeoutScheduled." << std::endl;
            timeoutScheduled = false; 
        }
	}

	// 2. Transition based on input.
    if (transitionTakenThisStep) goto end_step_processing_label; 

    std::cout << "Step: Checking for input-based transitions. lastInput = '" << lastInput << "'" << std::endl;
    if (!lastInput.empty()) { 
        for (const Transition& t : transitions) {
            std::cout << "Step: Evaluating input transition: From='" << automat->getStateName(t.getFromState())
                      << "' To='" << automat->getStateName(t.getToState())
                      << "' EventRequired='" << t.getInput() // <<<< THIS IS KEY - Must be "in" from parser
                      << "' Condition='[" << t.getCondition() << "]' Delay=" << t.getDelay() << std::endl;

            if (t.getFromState() == currentState->getId()) {
                std::cout << "Step:   Transition is from current state '" << currentState->getName() << "'." << std::endl;
                if (!t.getInput().empty()) { 
                    std::cout << "Step:   Transition requires specific input event '" << t.getInput() << "'." << std::endl;
                    if (t.getInput() == lastInput) { 
                        std::cout << "Step:   MATCH! Transition input event '" << t.getInput() << "' == lastInput '" << lastInput << "'." << std::endl;
                        std::cout << "Step:   Evaluating condition: [" << t.getCondition() << "]" << std::endl;
                        if (!ConditionEvaluator::evaluateCondition(t.getCondition(), automat)) {
                            std::cout << "Step:   Condition [" << t.getCondition() << "] evaluated to FALSE." << std::endl;
                            continue; 
                        }
                        std::cout << "Step:   Condition [" << t.getCondition() << "] evaluated to TRUE." << std::endl;

                        if (t.getDelay() > 0) {
                            std::cout << "Step:   Scheduling DELAYED input-triggered transition (delay: " << t.getDelay() << "ms) to '" << automat->getStateName(t.getToState()) << "'." << std::endl;
                            scheduledTimeoutTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(t.getDelay());
                            timeoutScheduled = true; 
                            transitionTakenThisStep = true; 
                            goto end_step_processing_label; 
                        }

                        std::cout << "Step:   Performing IMMEDIATE input-triggered transition to state '" << automat->getStateName(t.getToState()) << "'." << std::endl;
                        for (const State& s_target : states) {
                            if (s_target.getId() == t.getToState()) {
                                currentState = &s_target;
                                automat->updateStateTime();
                                timeoutScheduled = false; 
                                std::cout << "Step:   NEW current state after input: '" << currentState->getName() << "'" << std::endl;
                                DoAction(currentState->getOutput());
                                SendMessage();

                                for (const Transition& t2 : transitions) {
                                    if (t2.getFromState() == currentState->getId() && t2.getInput().empty() && t2.getDelay() > 0) {
                                        scheduledTimeoutTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(t2.getDelay());
                                        timeoutScheduled = true;
                                        std::cout << "Step:   Scheduled new timeout from state '" << currentState->getName() << "' for " << t2.getDelay() << "ms." << std::endl;
                                        break;
                                    }
                                }
                                transitionTakenThisStep = true;
                                goto end_step_processing_label; 
                            }
                        }
                    } else {
                        std::cout << "Step:   NO MATCH. Transition input event '" << t.getInput() << "' != lastInput '" << lastInput << "'." << std::endl;
                    }
                } else { 
                     std::cout << "Step:   Transition does not require a specific input event (t.getInput() is empty). Skipping for input-based check." << std::endl;
                }
            }
        }
    } else {
        std::cout << "Step: No lastInput to process for input-based transitions." << std::endl;
    }

end_step_processing_label: // Label for goto
    if (transitionTakenThisStep) {
        std::cout << "Step: A transition (or scheduling) was actioned. Consuming lastInput." << std::endl;
        lastInput = ""; 
    } else {
        std::cout << "Step: No transition was taken or scheduled in this Step execution." << std::endl;
    }
    std::cout << "-------- Interpret::Step() End --------" << std::endl;
}


// src/Shared/Interpret.cpp
void Interpret::ReceiveMessageLoop() {
    std::cout << "Interpret::ReceiveMessageLoop - Thread started (PID " << getpid() << ")." << std::endl;
    // initialGuiContactMade flag might not be strictly necessary if GUI always sends gui_ready on connect/reconnect.
    // The key is that AutomatonCommunicationManager updates its client_addr on ANY successful recvfrom.

    while (!exitRequested) {
        std::string received_msg_str;
        bool msg_received_flag = false;
        if (communicationManager) {
            msg_received_flag = communicationManager->ReceiveMessage(received_msg_str); // This updates client_addr in commManager
        } else {
            std::cerr << "Interpret::ReceiveMessageLoop - communicationManager is NULL." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            continue;
        }

        if (msg_received_flag && !received_msg_str.empty()) {
            std::cout << "Interpret::ReceiveMessageLoop - Message received from GUI: [" << received_msg_str << "]" << std::endl;

            if (received_msg_str.find("\"cmd\":\"gui_ready\";") != std::string::npos) {
                std::cout << "Interpret::ReceiveMessageLoop - GUI ready/re-ready message received." << std::endl;
                if (currentState && communicationManager && communicationManager->IsInitialized()) {
                    std::cout << "Interpret::ReceiveMessageLoop - Sending current state to GUI." << std::endl;
                    SendMessage();
                }
                continue; 
            }
            else if (received_msg_str.find("\"cmd\":\"shutdown\"") != std::string::npos || received_msg_str == "exit") {
                std::cout << "Interpret::ReceiveMessageLoop - Shutdown command received." << std::endl;
                {
                    std::lock_guard<std::recursive_mutex> lock(mtx);
                    exitRequested = true;
                }
                cv.notify_all();
                break; // Exit loop
            }
            else {
                // Any other message is treated as input data
                std::cout << "Interpret::ReceiveMessageLoop - Treating as input: [" << received_msg_str << "]" << std::endl;
                ParseInput(received_msg_str);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    std::cout << "Interpret::ReceiveMessageLoop - Thread exiting (PID " << getpid() << ")." << std::endl;
}

void Interpret::ParseInput(const std::string& rawInput) {
    std::cout << "Interpret::ParseInput: Received raw data '" << rawInput << "'" << std::endl;
	std::stringstream ss(rawInput);
	std::string token;
    bool anInputWasProcessed = false;

	size_t start = 0, end = 0;
	while ((end = rawInput.find(';', start)) != std::string::npos) {
		token = rawInput.substr(start, end - start);
        if (!token.empty()) {
            std::cout << "Interpret::ParseInput: Processing token '" << token << "'" << std::endl;
		    ProcessInputPair(token); 
            anInputWasProcessed = true;
        }
		start = end + 1;
	}
	if (start < rawInput.length()) { 
		token = rawInput.substr(start);
        if (!token.empty()) {
            std::cout << "Interpret::ParseInput: Processing final token '" << token << "'" << std::endl;
		    ProcessInputPair(token);
            anInputWasProcessed = true;
        }
	}
    
    if (anInputWasProcessed) {
        // std::lock_guard<std::mutex> lock(mtx); 
        std::lock_guard<std::recursive_mutex> lock(mtx);
        newInputAvailable = true; 
        std::cout << "Interpret::ParseInput: newInputAvailable set to TRUE. Current lastInput: '" << lastInput << "'" << std::endl;
        cv.notify_all(); // Wake up the main loop in Run()
    } else {
        std::cout << "Interpret::ParseInput: No valid tokens processed from rawInput '" << rawInput << "'" << std::endl;
    }
}

void Interpret::ProcessInputPair(const std::string& pair_str) { 
    std::cout << "Interpret::ProcessInputPair: Processing pair_str '" << pair_str << "'" << std::endl;
    size_t colonPos = pair_str.find(':');
    if (colonPos == std::string::npos) {
        std::cerr << "Interpret::ProcessInputPair: Malformed pair_str (no colon): '" << pair_str << "'" << std::endl;
        return;
    }
    std::string name_raw = pair_str.substr(0, colonPos);
    std::string value_raw = pair_str.substr(colonPos + 1);
    auto trim_whitespace = [](std::string s) { /* ... same trim lambda ... */ 
        s.erase(0, s.find_first_not_of(" \t\n\r\f\v"));
        s.erase(s.find_last_not_of(" \t\n\r\f\v") + 1);
        return s;
    };
    name_raw = trim_whitespace(name_raw);
    value_raw = trim_whitespace(value_raw);
    std::string name_final = name_raw;
    if (name_final.length() >= 2 && name_final.front() == '"' && name_final.back() == '"') {
        name_final = name_final.substr(1, name_final.length() - 2);
    }
    std::string value_final = value_raw;
    if (value_final.length() >= 2 && value_final.front() == '"' && value_final.back() == '"') {
        value_final = value_final.substr(1, value_final.length() - 2);
    }
    std::cout << "Interpret::ProcessInputPair: Parsed name_raw='" << name_raw << "', value_raw='" << value_raw << "'" << std::endl;
    std::cout << "Interpret::ProcessInputPair: Final name_final='" << name_final << "', value_final='" << value_final << "'" << std::endl;
    
    // std::lock_guard<std::mutex> lock(mtx); // Lock for modifying automat and lastInput
    std::lock_guard<std::recursive_mutex> lock(mtx);
    if (!automat->isInputDefined(name_final)) {
        std::cerr << "Interpret::ProcessInputPair: Warning: vstup \"" << name_final << "\" neni definovan.\n";
        return;
    }
    std::cout << "Interpret::ProcessInputPair: Input '" << name_final << "' is defined. Setting variable." << std::endl;
    automat->setVariable(name_final, value_final);
    lastInput = name_final; 
    std::cout << "Interpret::ProcessInputPair: lastInput globally set to '" << lastInput << "'" << std::endl;
}

void Interpret::SendMessage() {
    std::cout << "Interpret::SendMessage: Attempting to build and send status message." << std::endl;
    std::string msg_to_send; // Local variable
    { // Lock scope for accessing shared state (currentState, automat)
        // std::lock_guard<std::mutex> lock(mtx);
        std::lock_guard<std::recursive_mutex> lock(mtx);
        msg_to_send = BuildStatusMessage(); // Build message under lock
    }
    std::cout << "Interpret::SendMessage: Message to send: [" << msg_to_send << "]" << std::endl;

    if (communicationManager && communicationManager->IsInitialized()) {
	    if (!communicationManager->SendMessageToClient(msg_to_send)) {
            std::cerr << "Interpret::SendMessage: SendMessageToClient failed." << std::endl;
        } else {
            std::cout << "Interpret::SendMessage: Message sent to client successfully." << std::endl;
        }
    } else {
        std::cerr << "Interpret::SendMessage: communicationManager is null or not initialized. Cannot send." << std::endl;
    }
}

std::string Interpret::BuildStatusMessage() const {
    std::cout << "BuildStatusMessage: START" << std::endl; // Log function entry

    std::ostringstream result;

    if (currentState) {
        // It's good practice to check if automat is also valid before calling methods on it,
        // though in this context, if currentState is valid, automat should also be.
        if (automat) {
            std::cout << "BuildStatusMessage: Current state is '" << currentState->getName() 
                      << "' (ID: " << currentState->getId() << ")" << std::endl;
            result << "STAV:" << currentState->getName();
        } else {
            std::cout << "BuildStatusMessage: ERROR - currentState is set, but automat is NULL!" << std::endl;
            result << "STAV:ERROR_AUTOMAT_NULL"; // Indicate an error state
        }
    } else {
        std::cout << "BuildStatusMessage: currentState is NULL!" << std::endl;
        result << "STAV:UNKNOWN";
    }
    result << "\n"; // Line break after STAV line

    // Check if automat pointer is valid before trying to access its members
    if (!automat) {
        std::cout << "BuildStatusMessage: ERROR - automat pointer is NULL. Cannot get outputs or variables." << std::endl;
        // Append empty lines for outputs and variables to maintain message structure
        result << "\n"; // Empty output line
        result << "\n"; // Empty variable line
        std::cout << "BuildStatusMessage: END (automat was NULL). Message: [" << result.str() << "]" << std::endl;
        return result.str();
    }

    // --- DETAILED LOGGING FOR OUTPUTS ---
    std::cout << "BuildStatusMessage: --- Preparing Outputs Line ---" << std::endl;
    const auto& output_names = automat->getOutputs(); // This calls MooreAutomaton::getOutputs()
    std::cout << "BuildStatusMessage: automat->getOutputs() returned " << output_names.size() << " names." << std::endl;
    for(const std::string& on : output_names) {
        std::cout << "BuildStatusMessage:   Output Name from getOutputs(): '" << on << "'" << std::endl;
    }

    const auto& all_variables = automat->getVariables();
    bool first_output = true;
    for (const std::string& out_name : output_names) {
        std::cout << "BuildStatusMessage:  Processing declared output name '" << out_name << "'..." << std::endl;
        auto it = all_variables.find(out_name);
        if (it != all_variables.end()) {
            if (!first_output) {
                result << ";";
            }
            result << it->first << ":" << it->second;
            first_output = false;
            std::cout << "BuildStatusMessage:    Added to output line: " << it->first << ":" << it->second << std::endl;
        } else {
            std::cout << "BuildStatusMessage:    WARNING - Declared output '" << out_name << "' not found in current variables map." << std::endl;
        }
    }
    result << "\n"; // Line break after outputs line
    std::cout << "BuildStatusMessage: --- Output Line Constructed: [" << result.str().substr(result.str().find('\n')+1) /* crude way to get just output line */ << "] ---" << std::endl;

    std::cout << "BuildStatusMessage: Processing other variables section..." << std::endl;
    bool first_var = true;
    for (const auto& var_pair : all_variables) {
        bool is_output_variable = false;
        for(const std::string& out_n : output_names) {
            if (out_n == var_pair.first) {
                is_output_variable = true;
                break;
            }
        }
        if (is_output_variable) {
            std::cout << "BuildStatusMessage:  Skipping variable '" << var_pair.first << "' as it's already an output." << std::endl;
            continue; // Skip if it was already processed as an output
        }

        std::cout << "BuildStatusMessage:  Processing general variable '" << var_pair.first << "' with value '" << var_pair.second << "'." << std::endl;
        if (!first_var) {
            result << ";";
        }
        result << var_pair.first << ":" << var_pair.second;
        first_var = false;
    }

    result << "\n"; // Add a newline before the new time line

    // Add simulation time
    auto now = std::chrono::steady_clock::now();
    auto totalDuration = std::chrono::duration_cast<std::chrono::milliseconds>(now - simulationStartTime).count();
    result << "SIMTIME:" << totalDuration; // New line for simulation time
    // No final newline if this is the last piece of info.

    std::string final_msg = result.str();
    std::cout << "BuildStatusMessage: END. Final constructed message: [" << final_msg << "]" << std::endl;
    return final_msg;
}

void Interpret::DoAction(const std::string& actionCode) {
    std::cout << "Interpret::DoAction: Executing action code: '" << actionCode << "'" << std::endl;
	if (actionCode.empty()) {
        std::cout << "Interpret::DoAction: Action code is empty. Nothing to do." << std::endl;
		return;
	}
    // ConditionEvaluator methods will print their own logs
	ConditionEvaluator::executeAction(actionCode, automat); 
    std::cout << "Interpret::DoAction: Finished executing action code." << std::endl;
}