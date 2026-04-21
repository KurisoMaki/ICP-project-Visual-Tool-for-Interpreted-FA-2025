================================================================================
PROJECT: Visual Tool for Interpreted Finite Automata (ICP)
================================================================================

AUTHORS:
    - Sofiia Kucherenko (xkucer0v)
    - Tomáš Boudný (xboudn05)
    - Bedřich Petrášek (xpetra31)

--------------------------------------------------------------------------------
OVERVIEW:
--------------------------------------------------------------------------------

This project implements a visual tool for specifying, editing, generating code for,
and monitoring the execution of interpreted finite automata. The automaton model
is based on Moore machines, extended with variables, conditional transitions with
delays, and state actions.

The tool provides a graphical user interface (GUI) built with Qt/QML for visual
automaton design and real-time monitoring. The core automaton logic, including
the interpreter and parser, is implemented in C++. Communication between the GUI
and a running automaton interpreter instance is handled via UDP sockets.

--------------------------------------------------------------------------------
FEATURES & IMPLEMENTATION STATUS:
--------------------------------------------------------------------------------

This section details the implemented functionality according to the project
specification.

1.  VISUAL SPECIFICATION OF AUTOMATON:
    ------------------------------------
    -   **Visual Diagram (States and Transitions):**
        -   **Implemented Completely:** Users can visually create, place, and move states on a canvas. States are represented as circles.
        -   **Implemented Completely:** Users can visually create transitions (arrows) between states.
        -   **Implemented with Limitations:**
            -   Transition arrow curvature can be adjusted manually via a control handle after selection. Automatic layout/routing of arrows is basic.
            -   Self-loops are visually supported.
        -   **Not Implemented:** Advanced diagramming features like automatic layout, snapping to grid, or zooming/panning of the canvas.

    -   **Specification of Inputs, Outputs, Internal Variables:**
        -   **Implemented Completely:** Users can define a list of global input symbols for the automaton through the GUI.
        -   **Implemented Completely:** Users can define a list of global output symbols for the automaton through the GUI.
        -   **Implemented with Limitations:** Users can define internal variables (name and initial string value) through a dedicated dialog in the GUI. Type is implicitly string for definition, but treated as `int` by the C-like inscription language in conditions/actions.

    -   **Specification of Transition Conditions and State Actions (Inscription Language):**
        -   **Implemented Completely:** Transition labels in the GUI allow specifying the full transition string: `input_event_name [ bool_expr ] @ delay_in_ms_or_variable`. All parts are optional.
        -   **Implemented Completely:** State "outputs" in the GUI are treated as action scripts. These are simple C-like assignment statements or `output("name", value)` calls.
        -   **Supported Inscription Language Features (Subset of C/C++):**
            -   Variable access (e.g., `myVar`).
            -   Integer literals.
            -   `elapsed()` function in conditions and expressions.
            -   `valueof("input_name")` function to get the string value of an input (typically converted with `atoi`).
            -   `atoi(string_expr)` for string-to-integer conversion.
            -   Comparison operators: `==`, `!=`, `>`, `<`, `>=`, `<=`.
            -   Logical operators: `&&`, `||`, `!` (basic support, no complex nesting beyond simple chains).
            -   Arithmetic operators: `+`, `-`, `*`, `/` (integer arithmetic).
            -   Simple assignment: `variable = expression`.
            -   `output("output_name", expression)` function in state actions to set an output's value (which also updates the corresponding variable).
            -   `if {condition} {then_block} [else {else_block}]` construct in state actions (conditions use the same evaluation as transitions).
            -   `defined("variable_name")` function in conditions.
        -   **Not Implemented:** More complex C/C++ features like loops, user-defined functions within the inscription language, pointers, complex data structures directly in inscriptions.

2.  SAVING AND LOADING AUTOMATON SPECIFICATIONS:
    ---------------------------------------------
    -   **Implemented Completely:** The complete automaton specification (name, comment, inputs, outputs, variables, states with actions, transitions with details) can be saved to a human-readable text file.
    -   **Implemented Completely:** An automaton previously saved to a text file can be loaded back into the editor for further modification.
    -   **File Format:** Uses English keywords (Name:, Comment:, Inputs:, Outputs:, Variables:, States:, Transitions:) as per `parser.h` and examples. (See section "AUTOMATON TEXT FILE FORMAT SPECIFICATION" below for details).
    -   **Error Handling:** The parser reports errors (e.g., malformed lines, duplicate definitions) and stores them. Loading may partially succeed with errors reported. Name and States sections are considered mandatory for a successful basic load.

3.  CODE GENERATION, COMPILATION, EXECUTION, AND CONNECTION (Interpreter):
    ----------------------------------------------------------------------
    -   **"One-click" Generation, Compilation, Execution:**
        -   **Implemented with Limitations:** The "Simulate" button triggers the execution of the *currently designed* automaton. It does not "generate C++ code" in the sense of creating new `.cpp` files for each automaton. Instead, the existing `Interpret` class takes the `MooreAutomaton` data structure and executes it directly.
        -   The "Simulate" action saves the current automaton configuration to a temporary internal representation (or prompts for save if new), then forks a detached child process (`RunDetached`) running the `Interpret` instance for that automaton.
        -   The GUI's `AutomatonManager` saves a record of this running automaton (name, path, assigned port) to `~/.automaton_list.txt`.
    -   **Connection to Interpreter:**
        -   **Implemented Completely:** The GUI connects to the running interpreter instance via UDP sockets on a dynamically assigned port. (See section "COMMUNICATION PROTOCOL: GUI <-> AUTOMATON INTERPRETER" below for details).
    -   **Injecting Inputs:**
        -   **Implemented Completely:** During monitoring, the user can select a defined input symbol, enter a string value, and click "Inject" to send this input event to the running interpreter.
    -   **Receiving, Logging, Displaying Events in Real-Time:**
        -   **Implemented Completely:** The interpreter sends status messages (current state, variable values, output values, simulation time) to the GUI.
        -   **Implemented with Limitations:**
            -   The GUI displays the *current* values of inputs, outputs, and variables in dedicated "Live Data" panels.
            -   A simple "Simulation Time" display is present.
            -   **Not Implemented:** A detailed, scrollable textual log of all discrete events (state changes, inputs received, outputs generated with timestamps) over time. The current display is a snapshot.

4.  RUNTIME MONITORING:
    --------------------
    -   **Display Current State:**
        -   **Implemented Completely:** The currently active state in the running automaton is visually highlighted in the diagram in the GUI.
    -   **Display Last Known Values (Inputs, Outputs, Variables):**
        -   **Implemented Completely:** The "Live Data" panel in the GUI displays the current values of all defined inputs, outputs, and internal variables as reported by the interpreter.
    -   **Display Event Log:**
        -   **Partially Implemented:** As mentioned above, live values are displayed. A historical, timestamped event log is **not implemented**.
    -   **Asynchronous Input Injection:**
        -   **Implemented Completely:** Users can inject input values at any time while the automaton is running and being monitored.

5.  CONNECTING TO ALREADY RUNNING AUTOMATA:
    -----------------------------------------
    -   **Implemented Completely:**
        -   The "View running automatons" screen lists automatons previously started by the application (read from `~/.automaton_list.txt`).
        -   Selecting a running automaton and clicking "Connect" will:
            1.  Load the corresponding automaton definition file (`.txt`) into the editor view.
            2.  Establish a UDP connection to the interpreter running on the listed port.
            3.  Begin real-time monitoring (highlighting current state, displaying live data).
    -   **Requesting Termination:**
        -   **Implemented Completely:** When connected to a running automaton in "view only" (monitoring) mode, a "Stop Simulation" button appears. Clicking this sends a shutdown command to the interpreter process and removes its entry from the `~/.automaton_list.txt` file.

--------------------------------------------------------------------------------
ALGORITHM OF INTERPRETED TIMED AUTOMATON (Main Loop in Interpret::Step):
--------------------------------------------------------------------------------

The interpreter's main loop (`Interpret::RunChildProcess` calling `Interpret::Step`) generally follows the specified algorithm:

-   **Loop Condition:** Continues until an `exitRequested` flag is set (e.g., by a shutdown command from the GUI).
-   **Independent Transitions (Implicitly Handled by Priority):** The `Step` function prioritizes:
    1.  **Timeout Transitions:** Checks if any scheduled timeout from the current state has matured. If so, and its condition holds, the transition is taken, state action executed. A new timeout from the new state is scheduled if applicable.
    2.  **Input-Triggered Transitions:** If no timeout was taken, and a new external input (`lastInput`) is available and matches an event for a transition from the current state, and its condition holds:
        -   If immediate: change state, execute action.
        -   If delayed: schedule a timeout for this transition.
    3.  **Epsilon Transitions (Condition-only, no explicit event/timeout):**
        -   **Implemented with Limitations:** Purely condition-based transitions (no specific `input_event_name`, no `@delay`) are evaluated after input-triggered ones if no input-triggered transition was taken. If their condition is true, they are taken immediately. The specification "Dokud existuje na vstupu nezávislý proveditelný přechod" (while there is an input-independent executable transition) is handled by repeatedly evaluating such transitions if they lead to the same state and their conditions remain true, though a strict loop for *all* such transitions until none are possible within one `Step` is not explicitly implemented; rather, one such transition is prioritized if available. *[Self-correction: The current `Step` logic will take at most one transition per call. A true "while" loop for multiple immediate epsilon transitions within one step is not present but could be a point of discussion if needed for specific semantics.]*
-   **Timer Management:**
    -   `scheduledTimeoutTime` tracks the next due timeout.
    -   Timeouts are effectively "removed" by `timeoutScheduled = false` when taken or when transitioning to a new state that doesn't immediately schedule another one. The specification "Odstraň časovače přechodů z neaktuálních stavů" is handled by only considering timeouts relevant to the *current* state or those explicitly scheduled for future execution.
-   **Waiting:** The main loop uses `std::condition_variable_any::wait_for` to wait for either new input availability (signaled by the input receiver thread) or a short timeout (50ms polling interval). This covers "Pasivně čekej na časovač nebo externí vstup".
-   **External Input Processing:**
    -   A separate thread (`ReceiveMessageLoop`) listens for UDP messages.
    -   Received messages are parsed:
        -   "gui_ready": Triggers sending current status.
        -   "shutdown" or "exit": Sets `exitRequested`.
        -   Other messages: Parsed as input events/variable assignments (e.g., `"in":"1";`). `newInputAvailable` is set, and the main loop is notified.

--------------------------------------------------------------------------------
PROJECT STRUCTURE AND BUILD:
--------------------------------------------------------------------------------

-   **Model-GUI Separation:** Achieved through `MooreAutomatonModel` (Qt model) acting as a bridge to the core `MooreAutomaton` (C++ logic). `AutomatonManager` and `NetworkController` further decouple GUI actions from backend operations.
-   **Doxygen Documentation:** Generated via `make doxygen` into the `./doc/html/` directory. Source code includes Doxygen-style comments.
-   **Design Patterns:**
    -   **Model-View-Controller (MVC) / Model-View-ViewModel (MVVM) variant:** Qt's property binding and signal/slot mechanism facilitates this. `MooreAutomatonModel` is the Model, QML files are the View, and classes like `AutomatonManager` and `NetworkController` act as Controllers/ViewModels.
    -   **Facade:** `AutomatonListFacade` provides a simplified interface to manage the list of running automatons. `Parser` acts as a facade for file I/O.
    -   **Observer (Implicit via Qt Signals/Slots):** Used extensively for communication between C++ and QML, and between C++ objects.
-   **Qt Version:** Qt 5.12+ (as per `CMakeLists.txt` `find_package` and QML import versions).
-   **Portability:** Uses standard C++17 and Qt, designed for Linux and Windows. Platform-specific socket code is handled with `#ifdef _WIN32`.
-   **Build System:** CMake with a root `Makefile` for convenience targets (`make build`, `make run`, `make clean`, `make pack`, `make doxygen`).
-   **C++ Standard:** C++17.
-   **External Libraries:** None beyond standard C++ libraries and Qt. (No Boost).

--------------------------------------------------------------------------------
KNOWN ISSUES / LIMITATIONS / NOT IMPLEMENTED:
--------------------------------------------------------------------------------

-   **Platform Compatibility:**
    -   **Merlin Server:** The application is **not confirmed to build or run correctly on the `merlin.fit.vutbr.cz` server.** Due to potential differences in Qt versions, compiler environments, or system libraries, full functionality on Merlin is not guaranteed and has not been successfully tested.
    -   **General Portability:** While efforts were made for cross-platform compatibility (Linux/Windows via `#ifdefs` for socket code), the primary development and testing environment was **WSL (Windows Subsystem for Linux) with Ubuntu**. Consequently, the application is most likely to function as intended in this specific environment. Functionality on other Linux distributions or native Windows without WSL has not been extensively tested and may encounter issues.

-   **Event Log:** A detailed, timestamped, scrollable log of all runtime events (state changes, inputs, outputs, actions taken) is **not implemented**. The GUI currently only shows a snapshot of live values.
-   **Advanced Diagramming:** Features like auto-layout, grid snapping, zoom/pan for the automaton canvas are **not implemented**. Arrow curvature is manual.
-   **Complex Inscription Language Features:** Loops, user-defined functions, or complex C++ data structures within transition conditions or state actions are **not supported**. The inscription language is a defined subset.
-   **Error Reporting for Inscription Language:** Syntax errors in complex conditions or actions might lead to evaluation as `false` or `0` rather than specific parse errors shown to the user in the GUI during runtime. Parser (`loadFromFile`) provides some error reporting for the file format itself.
-   **Robustness of `RunDetached`:** While `fork` and `setsid` are used, more advanced daemonization features (e.g., PID file management, more robust signal handling beyond basic shutdown) are **not implemented**. Logging for detached processes is to files like `interpret_child_<port>_stdout.log` in the application's launch directory.
-   **Multiple Simultaneous Epsilon Transitions:** The `Interpret::Step` function will take at most one transition per call. If multiple immediate, condition-only (epsilon) transitions are enabled from a state, only one will be taken per step. A loop to clear all such "stable" transitions within a single conceptual time step is not present.
-   **Input Value Representation:** All inputs/outputs/variables are internally handled as strings by the GUI and base `MooreAutomaton` variable storage. Conversion (e.g., `atoi`) is done within the inscription language evaluation. Type safety beyond this is not enforced by the core model.
-   **Concurrent Access to `~/.automaton_list.txt`:** If multiple GUIs were to run simultaneously and modify this file, race conditions could occur. This is **not handled** (assumed single primary GUI managing instances).
-   **GUI Responsiveness during Blocking Operations (Minor):** While network ops are threaded, some file dialogs are modal. This is standard but worth noting.
-   **Socket Initialization on Windows (`AutomatonCommunicationManager`):** There was an observed issue where `AutomatonCommunicationManager::StartListening` could sometimes fail with `socket() == INVALID_SOCKET` on Windows, even after `initializeWinsock()` reported success. This behavior was intermittent and might be related to resource cleanup or specific Windows socket states. *(Self-correction: Added detail based on previous debugging logs shown).*
-   **Save Dialog Behavior:** Saving an automaton with a name that already exists in the `~/.automaton_list.txt` file but corresponds to a *different file path* will be prevented by the `AutomatonManager`. The user will need to rename their automaton in the editor or choose a different save file.
-   **Error Code from `AutomatonListFacade::SaveAutomaton`:** The `-2` error code for name collision when saving (if the name exists with a *different* path) is handled internally by `AutomatonManager` to prevent the save, but the GUI might just show a generic "save failed" if not specifically handled to show a more precise error.

--------------------------------------------------------------------------------
USE OF AI TOOLS:
--------------------------------------------------------------------------------

Generative AI tools, including OpenAI's ChatGPT, Anthropic's Claude, and Google's Gemini,
were utilized during the development of this project. Their use was primarily as
supportive instruments for learning, debugging, and refinement, rather than as
primary sources for core logic or direct code generation for substantial components.
We have adhered to academic integrity guidelines regarding the use of AI.

The specific areas where AI tools provided assistance include:

*   **Conceptual Understanding and API Exploration:**
    *   Clarifying specific C++17 features, Qt/QML concepts, or intricacies of POSIX APIs (e.g., `fork`, `setsid`, socket options).
    *   Understanding different approaches to inter-thread communication and synchronization within the `Interpret` class.

*   **Debugging Assistance:**
    *   Providing suggestions for potential causes of runtime errors or unexpected behavior, particularly with network communication (UDP message handling) and multi-threading.
    *   Helping interpret complex compiler or linker error messages.

*   **Code Refinement and Boilerplate Generation:**
    *   Offering suggestions for improving code readability or structure for certain helper functions (e.g., string manipulation in the parser, initial setup for socket communication).
    *   Generating basic boilerplate code for QML components or simple C++ class structures, which were then substantially modified and integrated.

*   **Documentation and Commenting:**
    *   Assisting in generating Doxygen comment templates for functions and classes.
    *   Proofreading and suggesting improvements for clarity and grammar in source code comments and this README document.

The core architectural design, the logic of the automaton interpreter (`Interpret` class), the file parsing mechanism (`Parser` class), the QML user interface structure (`AutomatEditor.qml`, etc.), and the specific implementation of the communication protocol between the GUI and the interpreter were conceived and implemented by the project authors.

All team members have reviewed and understand the entirety of the submitted codebase. AI tools served to augment our development process, accelerate learning in specific areas, and improve the overall quality of the code and documentation, but did not replace the fundamental design and implementation effort.

--------------------------------------------------------------------------------
HOW TO BUILD AND RUN:
--------------------------------------------------------------------------------

1.  **Prerequisites:**
    *   CMake (version 3.16+)
    *   A C++17 compliant compiler (e.g., GCC, Clang, MSVC)
    *   Qt (version 5.12 or newer, including QtQuick, QtQml, QtWidgets modules)
    *   Doxygen (for documentation generation)
    *   Graphviz (optional, for diagrams in Doxygen documentation)
    *   `zip` utility (for `make pack`)

2.  **Build:**
    ```bash
    make build
    ```
    (This will create a `build/` directory, run CMake, and then build the project).

3.  **Run the Application:**
    ```bash
    make run
    ```
    (This executes `build/ICP`).

4.  **Generate Documentation:**
    ```bash
    make doxygen
    ```
    (Output will be in `doc/html/index.html`).

5.  **Clean Build Files:**
    ```bash
    make clean
    ```
    (Removes `build/` and `doc/` directories, and any packed archive).

6.  **Create Submission Archive:**
    ```bash
    make pack
    ```
    (Creates `xlogin1-xlogin2-xlogin3.zip` in the root directory. Ensure TEAM_..._LOGIN variables in Makefile are set).

--------------------------------------------------------------------------------
EXAMPLE FILES:
--------------------------------------------------------------------------------

Example automaton definition files (`.txt`) are provided in the `./examples/` directory.
These can be loaded into the application via "Load From File" in the "View running
automatons" screen or by creating a new automaton, then saving its specification
(which can then be loaded later).

-   **`TOF5s.txt`**:
    -   **Description:** A simple Timer-Off Functor (TOF) with a fixed 5-second timeout.
    -   **Behavior:** When input `in` receives a value of `1`, an output `out` is set to `1`.
        When `in` receives `0`, the automaton transitions to a `TIMING` state. If `in`
        becomes `1` again during timing, it returns to `ACTIVE` (`out=1`). Otherwise,
        after a `timeout` (default 5000ms from a variable), it transitions to `IDLE`
        (`out=0`).
    -   **Demonstrates:** Basic input handling, state actions, timed transitions using a variable.

-   **`TOF.txt`**:
    -   **Description:** A more complex Timer-Off Functor that allows dynamic setting of the
        timeout duration and querying the remaining time.
    -   **Behavior:** Similar to `TOF5s.txt` but with additional inputs:
        -   `set_to`: Allows changing the `timeout` variable's value while in any state.
        -   `req_rt`: Triggers an update to the `rt` (remaining time) output.
        The `rt` output reflects the full timeout in `IDLE` and `ACTIVE` states, and
        the countdown (`timeout - elapsed()`) in the `TIMING` state.
    -   **Demonstrates:** More complex state actions involving `if {defined("input")}`,
        variable modification based on inputs, dynamic output based on `elapsed()`,
        and handling multiple inputs that don't necessarily cause state changes but
        affect internal variables or trigger specific outputs.

-   **`Cycle.txt`**:
    -   **Description:** A very simple automaton demonstrating purely timed, cyclic behavior.
    -   **Behavior:** The automaton consists of two states, `S0` and `S1`. It starts in `S0`.
        After 3000 milliseconds, it transitions to `S1`. From `S1`, after another 3000
        milliseconds, it transitions back to `S0`. This S0 -> S1 -> S0 cycle repeats
        indefinitely. It has no inputs, outputs, variables, or state actions.
    -   **Demonstrates:** Basic timed transitions (`@ delay`), inherent proactive behavior
        of the automaton without external stimuli, and the interpreter's handling of
        sequential timed events.

--------------------------------------------------------------------------------
NOTES:
--------------------------------------------------------------------------------

-   The application attempts to manage a list of running automatons in a file named `.automaton_list.txt` located in the user's home directory.
-   Detached automaton processes log their standard output and standard error to files named `interpret_child_<port>_stdout.log` and `interpret_child_<port>_stderr.log` respectively, in the directory from which the main GUI application was launched.
-   The communication protocol and file format are detailed below.

---
--------------------------------------------------------------------------------
COMMUNICATION PROTOCOL: GUI <-> AUTOMATON INTERPRETER
--------------------------------------------------------------------------------

This document describes the UDP-based communication protocol used between the Qt/QML Graphical User Interface (GUI) and the detached C++ Automaton Interpreter process.

**1. Overview**

The protocol is designed for the GUI to monitor the real-time status of a running automaton and to inject input events into it. The automaton interpreter acts as a server, listening on a dynamically assigned UDP port, and the GUI acts as a client.

Communication is primarily asynchronous:
*   The GUI can send input injection messages or commands at any time.
*   The interpreter periodically (or upon state change) sends status updates to the last known GUI client address.

**2. Transport Layer**

*   **Protocol:** UDP (User Datagram Protocol)
*   **Addressing:** The automaton interpreter listens on `127.0.0.1` (localhost) on a dynamically assigned port. This port is registered in the `~/.automaton_list.txt` file by the `AutomatonManager` when the interpreter is launched.
*   **Client Discovery:** The GUI learns the interpreter's port by reading the `~/.automaton_list.txt` file (for existing sessions) or by receiving the port number from `AutomatonManager` immediately after launching a new interpreter instance.
*   **Reliability:** UDP is an unreliable protocol. This simple protocol does not implement explicit acknowledgment or retransmission mechanisms. It relies on frequent status updates from the interpreter and the relatively stable nature of localhost communication. Lost messages might result in missed updates or unacknowledged input injections.

**3. Message Format**

*   **3.1. General Structure**

    Messages are plain text strings.

    *   **Interpreter to GUI (Status Updates):**
        Status messages consist of multiple lines, each terminated by a newline character (`\n`). The order of these lines is significant.
        ```
        STAV:<CurrentStateName>\n
        <OutputName1>:<OutputValue1>;<OutputName2>:<OutputValue2>;...\n
        <VariableName1>:<VariableValue1>;<VariableName2>:<VariableValue2>;...\n
        SIMTIME:<ElapsedMillisecondsSinceStart>
        ```
        - The "Outputs" line contains key-value pairs for all *declared* output symbols and their current values.
        - The "Variables" line contains key-value pairs for all other internal variables (not already listed as outputs).
        - If there are no outputs or no other variables, the respective line will be present but empty (just the newline).

    *   **GUI to Interpreter:**
        Messages are typically single-line strings composed of one or more key-value pairs, with each pair terminated by a semicolon (`;`).
        ```
        "key1":"value1";"key2":"value2";
        ```

*   **3.2. Key-Value Pairs**

    *   **Format:** `"key":"value"`
    *   **Keys and Values:** Both keys and values are typically enclosed in double quotes, especially if they might contain spaces or special characters, although the current parser in `Interpret::ProcessInputPair` and `CommunicationManager::decodeMessage` might be somewhat lenient if quotes are omitted for simple alphanumeric strings. It's best practice to include them for robustness.
    *   **Delimiter:** Semicolon (`;`) separates multiple key-value pairs in a single message string (primarily for GUI to Interpreter messages).

**4. Message Types**

*   **4.1. GUI to Interpreter**

    *   **4.1.1. Input Injection**
        *   **Purpose:** To provide an input event or set an automaton variable's value.
        *   **Format:** A single string containing one or more key-value pairs. Each key represents an input symbol name (which is also treated as a variable name by the interpreter).
        *   **Example:**
            ```
            "in":"1";
            ```
            (Injects input `in` with value `1`)
        *   **Interpreter Action:**
            1.  Parses each key-value pair.
            2.  For each pair, updates the corresponding variable in the `MooreAutomaton` instance.
            3.  Sets `lastInput` to the name of the input symbol.
            4.  Sets `newInputAvailable = true` and notifies the main interpreter loop.
            5.  The `Step()` function will then evaluate transitions.

    *   **4.1.2. GUI Ready / Re-Ready**
        *   **Purpose:** For the GUI to inform the interpreter that it is connected and ready to receive status updates.
        *   **Format:**
            ```
            "cmd":"gui_ready";
            ```
        *   **Interpreter Action:**
            1.  Updates its record of the client's address.
            2.  Immediately sends a full status update message back to the GUI.

    *   **4.1.3. Shutdown Command**
        *   **Purpose:** For the GUI to request the interpreter process to terminate.
        *   **Format:**
            ```
            "cmd":"shutdown";
            ```
        *   **Interpreter Action:**
            1.  Sets `exitRequested = true`.
            2.  Notifies waiting threads.
            3.  The interpreter attempts to clean up and exit.

*   **4.2. Interpreter to GUI**

    *   **4.2.1. Status Update**
        *   **Purpose:** To inform the GUI about the current state of the automaton.
        *   **Trigger:** Sent periodically, after a state change, or upon receiving "gui_ready".
        *   **Format:** Multi-line message as described in Section 3.1.
            *   `STAV:<CurrentStateName>\n`
            *   `Output1:Value1;Output2:Value2;...\n` (Declared outputs)
            *   `Variable1:Value1;Variable2:Value2;...\n` (Other variables)
            *   `SIMTIME:<Milliseconds>`
        *   **GUI Action:**
            1.  Parses the message.
            2.  Updates displayed current state, live data panels, and simulation time.

**5. Connection Lifecycle & Handshake**

1.  **Interpreter Start:** Launched by `AutomatonManager`, listens on a dynamic UDP port.
2.  **GUI Connection:** Initializes its UDP socket, resolves interpreter's address.
3.  **Initial GUI Ready:** GUI sends `"cmd":"gui_ready";`.
4.  **Interpreter Response:** Notes GUI address, sends a full Status Update.
5.  **Monitoring Phase:** GUI displays status; interpreter sends updates; GUI can inject inputs.
6.  **GUI Reconnect:** GUI can re-send `"cmd":"gui_ready";` if needed.
7.  **Shutdown:** GUI sends `"cmd":"shutdown";`; interpreter terminates.

**6. Error Handling**

*   **Malformed Messages:** Logged by receiver, typically continues operation.
*   **Network Errors (UDP):** Lost messages are generally not recovered. Socket errors are logged but usually don't terminate unless critical (e.g., initial `bind` failure).
*   **Interpreter Crashes:** GUI stops receiving updates. No explicit heartbeat.

---
--------------------------------------------------------------------------------
AUTOMATON TEXT FILE FORMAT SPECIFICATION
--------------------------------------------------------------------------------

This document describes the text file format used to define interpreted Moore automata for loading and saving via the `Parser` class.

**1. General Rules**

*   **Encoding:** Files should ideally be saved using UTF-8 encoding.
*   **Comments:** Lines beginning with the hash symbol (`#`) are treated as comments and are ignored by the parser.
*   **Whitespace:**
    *   Empty lines (containing only whitespace) are ignored.
    *   Leading and trailing whitespace (spaces, tabs, newlines, carriage returns) on each line is automatically trimmed before processing.
*   **Case Sensitivity:** Section keywords (`Name:`, `States:`, etc.) are case-sensitive. Names defined within the automaton (state names, variable names, input/output names) are also typically treated as case-sensitive.

**2. File Structure and Sections**

*   The file is divided into logical sections, each introduced by a specific **keyword** on a line by itself.
*   **Mandatory Sections:** These sections **must** be present for a valid automaton definition:
    *   `Name:` : Every automaton needs an identifier.
    *   `States:` : An automaton fundamentally requires at least one state to exist. The first state listed is designated as the initial state.
*   **Optional Sections:** These sections can be omitted if the automaton does not require them:
    *   `Comment:` : For descriptive text about the automaton.
    *   `Inputs:` : Omittable if the automaton does not react to external input events.
    *   `Outputs:` : Omittable if the automaton doesn't produce direct external signals.
    *   `Variables:` : Omittable if the automaton doesn't use internal variables.
    *   `Transitions:` : Omittable if the automaton consists of only a single state.
*   **Rationale for Optionality:** Provides flexibility for simpler automata without requiring empty sections.
*   **Section Order:** Recommended order for readability: `Name:`, `Comment:`, `Inputs:`, `Outputs:`, `Variables:`, `States:`, `Transitions:`.
    *   **Important Dependency Note:** States must be defined in `States:` *before* being referenced in `Transitions:`. Variables used in `@ variable_name` delays must be defined in `Variables:` *before* the transition referencing them.
*   **Duplicate Sections:** Using the same section keyword more than once will result in a parsing error.
*   **Content:** The content belonging to a section appears on the lines immediately following the section's keyword line.

**3. Section Details**

*   **`Name:`** (Mandatory)
    *   The single line immediately following `Name:` contains the name of the automaton.
    *   Example: `Name:\nTrafficLightController`

*   **`Comment:`** (Optional)
    *   All lines following `Comment:` until the next section keyword are treated as the comment text. Newlines are preserved.
    *   Example: `Comment:\nControls a simple traffic light sequence.\nHandles pedestrian request button.`

*   **`Inputs:`** (Optional)
    *   Each line following `Inputs:` defines one input port name. Duplicate names cause errors.
    *   Example: `Inputs:\ncar_sensor_north\npedestrian_button`

*   **`Outputs:`** (Optional)
    *   Each line following `Outputs:` defines one output port name. Duplicate names cause errors.
    *   Example: `Outputs:\nlight_north_red\nwalk_signal`

*   **`Variables:`** (Optional)
    *   Each line defines an internal variable: `type name = value;`
    *   `type`: **Limitation:** The current parser *ignores* this during loading. When saving, type is **hardcoded to `int`**.
    *   `name`: Variable name. Duplicates cause errors/warnings.
    *   `value`: Initial string value.
    *   `;` (Semicolon): Optional.
    *   Example: `Variables:\nint wait_time = 3000;\nbool pedestrian_waiting = false;`

*   **`States:`** (Mandatory)
    *   Each line defines a state: `NAME : { action_script }`
    *   `NAME`: Unique state name. Duplicates cause errors.
    *   `action_script`: Script executed upon entering this state (content between `{}`).
    *   **Initial State:** The **first** state defined is the initial state.
    *   Example: `States:\nNS_Green : { setOutputValue("light_north_green", "1"); }\nWalk : { setOutputValue("walk_signal", "1"); }`

*   **`Transitions:`** (Optional)
    *   Each line defines a transition: `FROM_STATE --> TO_STATE : details`
    *   `FROM_STATE`, `TO_STATE`: Must exist.
    *   `details`: Trigger, condition, delay (any order, space-separated):
        *   `input_event` (Optional): Input port name. First standalone word.
        *   `[ condition_script ]` (Optional): Boolean script. First valid `[...]` block.
        *   `@ delay` (Optional): Time delay. First valid `@...` specifier.
            *   `@ number`: Non-negative integer (ms).
            *   `@ variable_name`: **Limitation:** Resolved to int at parse time. If variable non-existent/negative, delay becomes 0. Only int delay saved.
    *   Example: `Transitions:\nNS_Green --> NS_Yellow : @ wait_time\nAll_Red --> Walk : pedestrian_button [ variableExists("pedestrian_waiting") ]`

**4. Complete Example (`TOF` Automaton)**

```txt
# Example: TOF Automaton

Name:
TOF

Comment:
Timer to off, umí nastavit timeout a na požádání sdělit zbývající čas timeru.

Inputs:
in
set_to
req_rt

Outputs:
out
rt

Variables:
int timeout = 5000;

States:
# First state listed is initial
IDLE : { if {defined("set_to")} { timeout = atoi(valueof("set_to"))};  output("out", 0);  output("rt", 0); }
ACTIVE : { if {defined("set_to")} { timeout = atoi(valueof("set_to"))};  output("out", 1);  output("rt", timeout); }
TIMING : { if {defined("set_to")} { timeout = atoi(valueof("set_to"))};  output("rt", timeout - elapsed() ); }

Transitions:
IDLE --> ACTIVE : in [ atoi(valueof("in")) == 1 ]
ACTIVE --> TIMING : in [ atoi(valueof("in")) == 0 ]
TIMING --> ACTIVE : in [ atoi(valueof("in")) == 1 ]
TIMING --> IDLE : @ timeout
IDLE --> IDLE : set_to
ACTIVE --> ACTIVE : set_to
TIMING --> TIMING : set_to
IDLE --> IDLE : req_rt
ACTIVE --> ACTIVE : req_rt
TIMING --> TIMING : req_rt