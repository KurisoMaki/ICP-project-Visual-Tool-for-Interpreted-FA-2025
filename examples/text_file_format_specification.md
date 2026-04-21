**Moore Automaton Text File Format Specification**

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
    *   `Inputs:` : Omittable if the automaton does not react to external input events (e.g., it's purely time-driven or sequence-generating).
    *   `Outputs:` : Omittable if the automaton's purpose is internal state management or calculation, and it doesn't produce direct external signals. The result might be its final state or internal variable values.
    *   `Variables:` : Omittable if the automaton doesn't use internal variables for conditions, actions, or delays.
    *   `Transitions:` : Omittable if the automaton consists of only a single state (it will remain in that state) or if transitions are not needed for the intended behavior (though usually required for dynamic automata).
*   **Rationale for Optionality:** The optional sections provide flexibility, allowing the format to cleanly represent simpler or specialized automata (like time-driven sequencers, single-state initializers, or input validators) without requiring empty sections in the definition file.
*   **Section Order:** While the parser can technically handle sections in any order, the **recommended order** for readability is:
    1.  `Name:`
    2.  `Comment:`
    3.  `Inputs:`
    4.  `Outputs:`
    5.  `Variables:`
    6.  `States:`
    7.  `Transitions:`
    *   **Important Dependency Note:** States must be defined in the `States:` section *before* they are referenced in the `Transitions:` section. Variables used in `@ variable_name` delays must be defined in the `Variables:` section *before* the transition referencing them.
*   **Duplicate Sections:** Using the same section keyword more than once will result in a parsing error.
*   **Content:** The content belonging to a section appears on the lines immediately following the section's keyword line.

**3. Section Details**

*   **`Name:`** (Mandatory)
    *   The single line immediately following `Name:` contains the name of the automaton.
    *   Example:
        ```
        Name:
        TrafficLightController
        ```

*   **`Comment:`** (Optional)
    *   All lines following `Comment:` until the next section keyword are treated as the comment text. Newlines are preserved.
    *   Example:
        ```
        Comment:
        Controls a simple traffic light sequence.
        Handles pedestrian request button.
        ```

*   **`Inputs:`** (Optional)
    *   Each line following `Inputs:` defines one input port name for the automaton.
    *   Names should typically follow identifier rules (e.g., letters, numbers, underscore, starting with a letter or underscore).
    *   Duplicate input names will cause a parsing error.
    *   Example:
        ```
        Inputs:
        car_sensor_north
        pedestrian_button
        ```

*   **`Outputs:`** (Optional)
    *   Each line following `Outputs:` defines one output port name.
    *   Duplicate output names will cause a parsing error.
    *   Example:
        ```
        Outputs:
        light_north_red
        light_north_green
        walk_signal
        ```

*   **`Variables:`** (Optional)
    *   Each line defines an internal automaton variable using the format: `type name = value;`
    *   `type`: The intended data type (e.g., `int`, `string`, `bool`, `float`). **Limitation:** The current parser *ignores* this type information during loading (as `MooreAutomaton` stores values as strings). When saving, the type is **hardcoded to `int`**.
    *   `name`: The variable name (should follow identifier rules). Duplicate names cause errors/warnings.
    *   `value`: The initial value. Stored as a string. Whitespace around the value is trimmed.
    *   `;` (Semicolon): Optional at the end of the line.
    *   Example:
        ```
        Variables:
        int wait_time = 3000;
        bool pedestrian_waiting = false;
        string current_phase = "NS_GREEN";
        ```

*   **`States:`** (Mandatory)
    *   Each line defines a state using the format: `NAME : { action_script }`
    *   `NAME`: The unique name of the state (identifier rules). Duplicate names cause errors.
    *   `action_script`: The script executed upon entering this state. The content between the curly braces `{}` is stored literally (including internal whitespace).
    *   **Initial State:** The **first** state defined in this section is automatically considered the initial state of the automaton.
    *   Example:
        ```
        States:
        NS_Green : { setOutputValue("light_north_green", "1"); setOutputValue("light_north_red", "0"); updateStateTime(); }
        NS_Yellow : { setOutputValue("light_north_green", "0"); /* Yellow light logic maybe */ }
        All_Red : { setOutputValue("light_north_red", "1"); setOutputValue("walk_signal", "0"); }
        Walk : { setOutputValue("walk_signal", "1"); }
        ```

*   **`Transitions:`** (Optional)
    *   Each line defines a transition between two states: `FROM_STATE --> TO_STATE : details`
    *   `FROM_STATE`: The name of the source state (must exist).
    *   `TO_STATE`: The name of the target state (must exist).
    *   `details`: Specifies the trigger, condition, and delay. It can contain zero or more of the following components, separated by spaces, in **any order**:
        *   `input_event` (Optional): An input port name (e.g., `pedestrian_button`). If present, this transition is only considered when this specific input event occurs. Only the *first* standalone word (not in `[]`, not after `@`) is treated as the input event.
        *   `[ condition_script ]` (Optional): A boolean condition script enclosed in square brackets. The script is stored literally. Only the *first* valid `[...]` block found is used.
        *   `@ delay` (Optional): A time delay specifier. Only the *first* valid `@...` specifier found is used.
            *   `@ number`: A non-negative integer (milliseconds).
            *   `@ variable_name`: The name of a variable defined in `Variables:`. **Limitation:** When loading, the parser resolves this variable to its integer value *at parse time*. The fact that it was specified via a variable is lost. If the variable doesn't exist or resolves negatively, the delay becomes 0 and an error is reported. When saving, only the resolved integer delay (if > 0) is written.
    *   Example:
        ```
        Transitions:
        NS_Green --> NS_Yellow : @ wait_time
        NS_Yellow --> All_Red : @ 1500
        All_Red --> Walk : pedestrian_button [ variableExists("pedestrian_waiting") ]
        Walk --> All_Red : @ 5000
        All_Red --> NS_Green : [ !variableExists("pedestrian_waiting") ] @ 1000 # Go back if no pedestrian
        NS_Green --> NS_Green : car_sensor_north # Stay green if car detected (example)
        ```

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
```

---