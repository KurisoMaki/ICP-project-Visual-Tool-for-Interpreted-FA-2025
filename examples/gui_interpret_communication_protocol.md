# Communication Protocol: GUI <-> Automaton Interpreter

This document describes the UDP-based communication protocol used between the Qt/QML Graphical User Interface (GUI) and the detached C++ Automaton Interpreter process.

## Table of Contents

1.  [Overview](#overview)
2.  [Transport Layer](#transport-layer)
3.  [Message Format](#message-format)
    *   [General Structure](#general-structure)
    *   [Key-Value Pairs](#key-value-pairs)
4.  [Message Types](#message-types)
    *   [GUI to Interpreter](#gui-to-interpreter)
        *   [Input Injection](#input-injection)
        *   [GUI Ready / Re-Ready](#gui-ready--re-ready)
        *   [Shutdown Command](#shutdown-command)
    *   [Interpreter to GUI](#interpreter-to-gui)
        *   [Status Update](#status-update)
5.  [Connection Lifecycle & Handshake](#connection-lifecycle--handshake)
6.  [Error Handling](#error-handling)

## 1. Overview

The protocol is designed for the GUI to monitor the real-time status of a running automaton and to inject input events into it. The automaton interpreter acts as a server, listening on a dynamically assigned UDP port, and the GUI acts as a client.

Communication is primarily asynchronous:
*   The GUI can send input injection messages or commands at any time.
*   The interpreter periodically (or upon state change) sends status updates to the last known GUI client address.

## 2. Transport Layer

*   **Protocol:** UDP (User Datagram Protocol)
*   **Addressing:** The automaton interpreter listens on `127.0.0.1` (localhost) on a dynamically assigned port. This port is registered in the `~/.automaton_list.txt` file by the `AutomatonManager` when the interpreter is launched.
*   **Client Discovery:** The GUI learns the interpreter's port by reading the `~/.automaton_list.txt` file (for existing sessions) or by receiving the port number from `AutomatonManager` immediately after launching a new interpreter instance.
*   **Reliability:** UDP is an unreliable protocol. This simple protocol does not implement explicit acknowledgment or retransmission mechanisms. It relies on frequent status updates from the interpreter and the relatively stable nature of localhost communication. Lost messages might result in missed updates or unacknowledged input injections.

## 3. Message Format

### 3.1. General Structure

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

### 3.2. Key-Value Pairs

*   **Format:** `"key":"value"`
*   **Keys and Values:** Both keys and values are typically enclosed in double quotes, especially if they might contain spaces or special characters, although the current parser in `Interpret::ProcessInputPair` and `CommunicationManager::decodeMessage` might be somewhat lenient if quotes are omitted for simple alphanumeric strings. It's best practice to include them for robustness.
*   **Delimiter:** Semicolon (`;`) separates multiple key-value pairs in a single message string (primarily for GUI to Interpreter messages).

## 4. Message Types

### 4.1. GUI to Interpreter

#### 4.1.1. Input Injection

*   **Purpose:** To provide an input event or set an automaton variable's value.
*   **Format:** A single string containing one or more key-value pairs. Each key represents an input symbol name (which is also treated as a variable name by the interpreter).
*   **Example:**
    ```
    "in":"1";
    ```
    (Injects input `in` with value `1`)
    ```
    "target_temp":"25";"mode_manual":"true";
    ```
    (Injects two inputs/variables simultaneously)
*   **Interpreter Action:**
    1.  Parses each key-value pair.
    2.  For each pair, updates the corresponding variable in the `MooreAutomaton` instance (using `automat->setVariable(key, value)`).
    3.  Sets `lastInput` to the name of the input symbol from the (typically first or most relevant) key-value pair.
    4.  Sets `newInputAvailable = true` and notifies the main interpreter loop.
    5.  The `Step()` function will then evaluate transitions based on this `lastInput` and the updated variable values.

#### 4.1.2. GUI Ready / Re-Ready

*   **Purpose:** For the GUI to inform the interpreter that it is connected (or re-connected) and ready to receive status updates. This is important because UDP is connectionless, and the interpreter needs to know the client's address to send status messages.
*   **Format:**
    ```
    "cmd":"gui_ready";
    ```
*   **Interpreter Action:**
    1.  Upon receiving this message, the interpreter's `AutomatonCommunicationManager` updates its record of the client's address (from the source of the UDP datagram).
    2.  The interpreter then immediately sends a full status update message back to the GUI.

#### 4.1.3. Shutdown Command

*   **Purpose:** For the GUI to request the interpreter process to terminate gracefully.
*   **Format:**
    ```
    "cmd":"shutdown";
    ```
    (A simple `"exit";` might also be recognized by some older logic, but `"cmd":"shutdown";` is preferred).
*   **Interpreter Action:**
    1.  Sets `exitRequested = true`.
    2.  Notifies any waiting threads (e.g., the main interpreter loop).
    3.  The main loop and communication thread will then attempt to clean up and exit.

### 4.2. Interpreter to GUI

#### 4.2.1. Status Update

*   **Purpose:** To inform the GUI about the current state of the automaton.
*   **Trigger:** Sent periodically by the interpreter, or immediately after a state change, or upon receiving a "gui_ready" message.
*   **Format:** Multi-line message as described in [Section 3.1](#general-structure).
    ```
    STAV:<CurrentStateName>\n
    <Output1>:<Value1>;<Output2>:<Value2>;...\n
    <Variable1>:<Value1>;<Variable2>:<Value2>;...\n
    SIMTIME:<Milliseconds>
    ```
    *   **Line 1 (`STAV:`):** The name of the automaton's current state.
        *   Example: `STAV:IDLE`
    *   **Line 2 (Outputs):** Semicolon-separated key-value pairs for all *declared* output symbols and their current values. If no outputs are defined or none have values, this line might be empty before the `\n`.
        *   Example: `out:0;rt:5000`
        *   Example (no outputs with values): `\n`
    *   **Line 3 (Variables):** Semicolon-separated key-value pairs for all internal variables that are *not* also declared outputs. If no such variables exist or none have values, this line might be empty before the `\n`.
        *   Example: `timeout:5000;counter:10`
        *   Example (no other variables): `\n`
    *   **Line 4 (`SIMTIME:`):** The total elapsed simulation time in milliseconds since the interpreter started.
        *   Example: `SIMTIME:15320`
*   **GUI Action:**
    1.  Parses the multi-line message.
    2.  Updates the displayed current state in the automaton diagram.
    3.  Updates the "Live Data" panels with the received output and variable values.
    4.  Updates the displayed simulation time.

## 5. Connection Lifecycle & Handshake

1.  **Interpreter Start:** `AutomatonManager` launches the `Interpret` process (detached). The interpreter's `AutomatonCommunicationManager` starts listening on a dynamically assigned UDP port. This port is recorded.
2.  **GUI Connection (New Session or Existing):**
    *   The GUI (via `NetworkController` and `GUICommunicationManager`) initializes its UDP socket (binding to an ephemeral port).
    *   It resolves the interpreter's address (`127.0.0.1` and the recorded port).
3.  **Initial GUI Ready:** The GUI sends a `"cmd":"gui_ready";` message to the interpreter.
4.  **Interpreter Response:** Upon receiving `"cmd":"gui_ready";`, the interpreter:
    *   Notes the source IP and port of the GUI's message. This becomes the target address for subsequent status updates.
    *   Immediately sends a full [Status Update](#status-update) message back to the GUI.
5.  **Monitoring Phase:**
    *   The GUI displays the received status.
    *   The interpreter continues its `Step()` loop, sending [Status Update](#status-update) messages periodically or on state changes.
    *   The GUI can send [Input Injection](#input-injection) messages as needed.
6.  **GUI Reconnect (if necessary):** If the GUI is restarted or loses context, it can re-send `"cmd":"gui_ready";` to ensure the interpreter has its current address.
7.  **Shutdown:**
    *   The GUI sends a [Shutdown Command](#shutdown-command).
    *   The interpreter sets its `exitRequested` flag, cleans up (joins threads, closes sockets), and terminates.

## 6. Error Handling

*   **Malformed Messages:**
    *   Interpreter: If it receives a malformed message from the GUI, `ParseInput` or `ProcessInputPair` might log an error to its console/log file but will generally try to continue.
    *   GUI: If it receives a malformed status message from the interpreter, the QML `processMessage` function might fail to parse some parts, potentially leading to an inconsistent display. Errors are logged to the QML console.
*   **Network Errors (UDP):**
    *   UDP does not guarantee delivery. Lost messages are generally not recovered by this protocol.
    *   Socket errors during send/receive operations are logged to `stderr` (for the interpreter) or the QML console/Qt debug output (for the GUI), but typically do not terminate the application unless it's a critical setup error (e.g., `bind` failure).
*   **Interpreter Crashes:** If the interpreter process crashes, the GUI will stop receiving status updates. The `NetworkController` does not have an explicit heartbeat mechanism to detect this beyond the cessation of messages.

---