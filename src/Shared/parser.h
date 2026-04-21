/**
 * @file parser.h
 * @brief Header file for the static Parser class, designed for loading MooreAutomaton
 *        definitions from and saving them to a specific text file format.
 * @author Sofiia Kucherenko (xkucer0v)
 *
 * This file defines the `ParseError` structure to report issues encountered during
 * file parsing and the `Parser` class itself, which contains static methods
 * for these file operations. The parser expects a file format that uses
 * English keywords and adheres to a defined syntax (which should be documented
 * externally, e.g., in a README or design document, detailing sections like
 * "NAME:", "COMMENT:", "INPUTS:", "OUTPUTS:", "VARIABLES:", "STATES:", "TRANSITIONS:").
 */

#ifndef PARSER_H
#define PARSER_H

#include "automat.h" // For MooreAutomaton class definition

#include <string>
#include <vector>
#include <fstream>   // For std::ifstream, std::ofstream
#include <sstream>   // For std::stringstream, std::istringstream
#include <iostream>  // For std::cerr (used in optional logging within addError)
#include <regex>     // Potentially used internally by parser logic (not directly exposed)
#include <iomanip>   // For std::quoted (if used in saving/loading strings with spaces)
#include <stdexcept> // For standard exceptions (though ParseError is custom)

/**
 * @struct ParseError
 * @brief A structure to encapsulate information about an error encountered during
 *        the parsing of an automaton definition file.
 */
struct ParseError {
    int lineNumber = -1;    ///< The line number in the input file where the error occurred.
                            ///< Set to -1 if the error is not specific to a line (e.g., file not found).
    std::string message;    ///< A human-readable message describing the nature of the error.
};

/**
 * @class Parser
 * @brief A utility class providing static methods for parsing MooreAutomaton
 *        definitions from a text file and serializing `MooreAutomaton` objects
 *        back to this format.
 *
 * The class uses a defined text-based file format with specific English keywords
 * to delimit sections and define automaton components (e.g., states, transitions, variables).
 * All methods are static, so no instantiation of the `Parser` class is needed.
 */
class Parser {
public:
    /**
     * @brief Loads a Moore automaton's definition from a specified text file.
     *
     * The method reads the file line by line, parsing different sections (like NAME,
     * INPUTS, STATES, TRANSITIONS) according to the defined format.
     * The provided `automaton` object is first cleared and then populated with the
     * data read from the file.
     *
     * @param filename The full path and name of the file to load the automaton from.
     * @param automaton A reference to a `MooreAutomaton` object that will be
     *                  populated with the loaded data. Any existing data in this
     *                  object will be cleared before loading.
     * @param errors A reference to a `std::vector<ParseError>` where any errors
     *               or warnings encountered during parsing will be added. The caller
     *               should check this vector even if the function returns true,
     *               as non-fatal errors might have occurred.
     * @return `true` if the file was successfully opened and the basic parsing process
     *         completed (meaning essential sections were found, though they might contain
     *         errors detailed in the `errors` vector).
     *         `false` if a fatal error occurred (e.g., file cannot be opened,
     *         critical sections are missing entirely, or an unrecoverable syntax error
     *         is detected early).
     *         Regardless of the return value, the `errors` vector should always be
     *         inspected for detailed error information.
     */
    static bool loadFromFile(const std::string& filename, MooreAutomaton& automaton, std::vector<ParseError>& errors);

    /**
     * @brief Saves the definition of a given `MooreAutomaton` object to a text file.
     *
     * The automaton's components (name, comment, inputs, outputs, variables, states,
     * transitions) are serialized into the defined text format using English keywords.
     * The output file will be overwritten if it already exists.
     *
     * @param filename The full path and name of the file where the automaton
     *                 definition should be saved.
     * @param automaton A const reference to the `MooreAutomaton` object whose
     *                  definition is to be saved.
     * @return `true` if the automaton was successfully saved to the file.
     *         `false` if an error occurred (e.g., the file could not be opened
     *         for writing).
     */
    static bool saveToFile(const std::string& filename, const MooreAutomaton& automaton);

private:
    /**
     * @brief Private helper function to consistently create and add a `ParseError`
     *        to the provided error list.
     *
     * This centralizes error reporting, making it easier to manage error formatting
     * and potential logging.
     *
     * @param errors A reference to the vector where `ParseError` objects are collected.
     * @param line The line number where the error occurred. Use -1 if not line-specific.
     * @param msg The descriptive error message.
     */
    static void addError(std::vector<ParseError>& errors, int line, const std::string& msg) {
        // Explicit construction of ParseError, then push_back
        errors.push_back(ParseError{line, msg});

        // Optional: Uncomment for immediate debug logging during development.
        // std::cerr << "Parse Error [Line "
        //           << (line < 0 ? "N/A" : std::to_string(line))
        //           << "]: " << msg << std::endl;
    }

    /**
     * @brief Private helper function to trim leading and trailing whitespace characters
     *        (space, tab, newline, carriage return) from a string.
     *
     * @param str The input string to be trimmed.
     * @return A new string with whitespace removed from both ends. Returns an empty
     *         string if the input string consists only of whitespace or is empty.
     */
    static std::string trim(const std::string& str) {
        // Find the first non-whitespace character
        size_t first = str.find_first_not_of(" \t\n\r");
        // If the string is all whitespace, return an empty string
        if (std::string::npos == first) {
            return "";
        }
        // Find the last non-whitespace character
        size_t last = str.find_last_not_of(" \t\n\r");
        // Return the substring containing non-whitespace characters
        return str.substr(first, (last - first + 1));
    }
};

#endif // PARSER_H