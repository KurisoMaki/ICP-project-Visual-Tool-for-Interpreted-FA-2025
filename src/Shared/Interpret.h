/**
 * @file Interpret.h
 * @brief Defines the Interpret class, responsible for executing a Moore automaton,
 *        handling its state transitions, processing inputs, managing timeouts,
 *        and communicating with external entities (e.g., a GUI).
 * @author Tomáš Boudný (xboudn05), Sofiia Kucherenko (xkucer0v)
 */

#ifndef INTERPRET_H
#define INTERPRET_H

#include "automat.h"            // For MooreAutomaton class definition
#include "ConditionEvaluator.h" // For evaluating transition conditions and actions
#include "communicationManager.h" // For AutomatonCommunicationManager to handle network comms

#include <string>
#include <vector>
#include <chrono>    // For time-related operations (timeouts, elapsed time)
#include <thread>    // For running communication in a separate thread
#include <mutex>     // For std::recursive_mutex, std::unique_lock for thread synchronization
#include <condition_variable> // For std::condition_variable_any for thread signaling
#include <iostream>  // For std::cout, std::cerr (debugging/logging)
#include <sstream>   // For std::ostringstream, std::stringstream (message building)
#include <unordered_set> // For BuildStatusMessage, if used for efficient lookups

// Includes for RunDetached (primarily for POSIX-like systems)
#include <unistd.h>    // For fork(), setsid(), close()
#include <sys/types.h> // For pid_t
#include <sys/stat.h>  // For umask(), open() modes
#include <fcntl.h>     // For open(), O_RDWR, O_CREAT, etc.
#include <csignal>     // For signal handling (e.g., SIGTERM, SIGHUP) if implemented
#include <cerrno>      // For errno

/**
 * @class Interpret
 * @brief Executes and manages the runtime behavior of a Moore automaton.
 *
 * The Interpret class takes a MooreAutomaton instance and simulates its execution.
 * It handles state transitions based on inputs, conditions, and timeouts.
 * It also manages communication with a GUI or other external systems via
 * an `AutomatonCommunicationManager`, typically running input reception in a
 * separate thread. The class supports running the automaton as a detached
 * daemon process or as a child process.
 */
class Interpret {
public:
    /**
     * @brief Constructs an Interpret object.
     * @param automat_ptr A pointer to the MooreAutomaton instance to be interpreted.
     *                    The Interpret class will manage the execution of this automaton.
     *                    The automaton object's lifetime must be managed externally
     *                    and must outlive the Interpret instance if not run detached.
     */
    Interpret(MooreAutomaton* automat_ptr);

    /**
     * @brief Destructor for the Interpret class.
     *        Responsible for cleaning up resources, such as stopping the
     *        communication manager, joining the input receiver thread,
     *        and deleting dynamically allocated objects like `communicationManager`.
     */
    ~Interpret();

    /**
     * @brief Runs the automaton interpreter in a detached (daemonized) mode on POSIX-like systems.
     * This involves forking, creating a new session, redirecting standard I/O,
     * and then starting the main interpretation loop (`RunChildProcess`).
     * @param port The network port on which the automaton should listen for communication
     *             (e.g., from a GUI).
     */
    void RunDetached(int port);

    /**
     * @brief Runs the main interpretation loop of the automaton.
     * This function initializes communication, starts the input receiving thread,
     * and enters a loop where it repeatedly calls `Step()` to advance the automaton's state.
     * This is the core logic that executes whether run detached or directly.
     * @param port The network port for communication.
     * @return An exit code (typically 0 for normal termination, non-zero for errors).
     */
    int RunChildProcess(int port);

private:
    /**
     * @brief Executes one step of the automaton's simulation.
     *
     * In a single step, the interpreter:
     * 1. Checks for and processes any available external inputs.
     * 2. Evaluates transitions from the current state:
     *    - Checks for timed transitions (timeouts) that have matured.
     *    - Checks for event-triggered transitions whose conditions are met.
     *    - Checks for epsilon transitions (condition-only) whose conditions are met.
     * 3. If a valid transition is found, it performs the state change,
     *    executes any associated actions (`DoAction`), updates the current state,
     *    and resets timers/timeout logic as needed.
     * 4. Sends status updates via the communication manager.
     */
    void Step();

    /**
     * @brief Executes the action code associated with a transition.
     * Uses `ConditionEvaluator::executeAction` to parse and run the action string.
     * @param actionCode The string containing action statements to execute.
     */
    void DoAction(const std::string& actionCode);

    // --- Communication ---

    /**
     * @brief Sends the current status of the automaton to the connected client.
     * Builds a status message using `BuildStatusMessage` and sends it via
     * the `communicationManager`.
     */
    void SendMessage();

    /**
     * @brief Constructs a string message representing the current status of the automaton.
     * This typically includes the current state, variable values, output values, etc.
     * @return A string formatted for communication (e.g., key-value pairs).
     */
    std::string BuildStatusMessage() const;

    /**
     * @brief The main loop for the input receiving thread.
     * Continuously attempts to receive messages from the communication channel
     * (e.g., from a GUI). When a message is received, it's parsed using `ParseInput`.
     * This loop runs until `exitRequested` is true.
     */
    void ReceiveMessageLoop();

    // --- Input Processing ---

    /**
     * @brief Parses a raw input string received from an external source (e.g., GUI).
     * The raw input might contain multiple input events or variable assignments.
     * It typically splits the input into pairs and processes each using `ProcessInputPair`.
     * @param rawInput The raw string received over the communication channel.
     */
    void ParseInput(const std::string& rawInput);

    /**
     * @brief Processes a single input "pair" (e.g., "inputName=value" or "variableName=value").
     * This method updates the automaton's internal state (e.g., sets an input flag,
     * changes a variable value) based on the parsed pair. It sets `newInputAvailable`
     * to signal the main `Step` loop.
     * @param pair A string representing a single input event or variable assignment.
     */
    void ProcessInputPair(const std::string& pair);

    // --- Member Variables ---

    MooreAutomaton* automat;      ///< Pointer to the MooreAutomaton instance being interpreted.
    const State* currentState;    ///< Pointer to the current active state object within the automaton. Initialized to the automaton's start state.
    const std::vector<Transition>& transitions; ///< A const reference to the automaton's list of transitions (for efficient access).
    const std::vector<State>& states;           ///< A const reference to the automaton's list of states (for efficient access).

    std::string lastInput;        ///< Stores the name of the last input event/port that triggered a change or was received.

    // --- Threading and Synchronization ---
    std::thread inputReceiveThread; ///< Thread object for running `ReceiveMessageLoop` asynchronously.

    /**
     * @brief Recursive mutex for protecting shared data accessed by the main interpretation
     *        thread and the input receiving thread. Shared data includes `lastInput`,
     *        `newInputAvailable`, `exitRequested`, and potentially automaton variables
     *        if modified by external input. A recursive mutex allows a thread that
     *        already holds the lock to acquire it again, which can be useful in
     *        some complex call patterns (though should be used judiciously).
     */
    std::recursive_mutex mtx;

    /**
     * @brief Condition variable (any type, compatible with `std::recursive_mutex`)
     *        used for signaling between threads. For example, the input receiving thread
     *        can signal the main loop when `newInputAvailable` becomes true, or the main
     *        loop can signal the input thread when `exitRequested` is set.
     */
    std::condition_variable_any cv;

    bool newInputAvailable = false; ///< Flag set by the input receiving thread when new input has been processed and is ready for the `Step` function.
    bool exitRequested = false;     ///< Flag used to signal all threads (main loop, input receiver) that they should terminate gracefully.

    // --- Timeout Handling ---
    std::chrono::steady_clock::time_point scheduledTimeoutTime; ///< Stores the time point when the next active timeout is expected to occur.
    bool timeoutScheduled = false;     ///< Flag indicating whether a timeout is currently scheduled.
    // std::vector<const Transition*> activeTimedTransitions; // More complex: If multiple distinct timed transitions can be active concurrently.

    /**
     * @brief Pointer to the communication manager instance used for network communication
     *        (e.g., with a GUI). Dynamically allocated and managed by the Interpret class.
     */
    AutomatonCommunicationManager* communicationManager;

    /**
     * @brief Timestamp marking the start of the simulation or interpretation.
     *        Can be used for global timing or logging.
     */
    std::chrono::steady_clock::time_point simulationStartTime;
};

#endif // INTERPRET_H