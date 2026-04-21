/**
 * @file ConditionEvaluator.h
 * @brief Defines the ConditionEvaluator class, responsible for parsing and evaluating
 *        conditions and executing actions defined in transition strings of a Moore automaton.
 * @author Tomáš Boudný (xboudn05), Sofiia Kucherenko (xkucer0v)
 */

#ifndef CONDITION_EVALUATOR_H
#define CONDITION_EVALUATOR_H

#include <string>
#include "automat.h" // For MooreAutomaton class, used to access variables and state
#include <regex>     // For regular expression matching, likely used in parsing
#include <iostream>  // Potentially for debugging or error output
#include <cstdlib>   // For functions like std::atoi or std::stod if used in evaluation

/**
 * @class ConditionEvaluator
 * @brief A utility class providing static methods to evaluate transition conditions
 *        and execute actions associated with a Moore automaton.
 *
 * This class parses string-based expressions that can involve automaton variables,
 * state information (like `elapsed()`), and basic arithmetic or logical operations.
 * It determines if a condition for a transition is met and can execute simple
 * assignment actions, typically modifying automaton variables.
 */
class ConditionEvaluator {
public:
    /**
     * @brief Evaluates a complex condition string in the context of a given Moore automaton.
     *
     * The condition string can involve logical operators (AND, OR, NOT - assumed by typical usage),
     * comparisons, and references to automaton variables or state (e.g., `elapsed()`).
     *
     * @param expr The condition string to evaluate (e.g., "varA > 10 && elapsed() < 5000").
     * @param automaton A pointer to the MooreAutomaton instance, providing context
     *                  (variables, current state information) for the evaluation.
     * @return True if the condition evaluates to true, false otherwise.
     *         Returns false or throws an exception if the expression is malformed
     *         or contains undefined variables.
     */
    static bool evaluateCondition(const std::string& expr, MooreAutomaton* automaton);

    /**
     * @brief Executes a block of action code, typically assignment statements,
     *        in the context of a given Moore automaton.
     *
     * The action code usually consists of one or more statements that modify
     * automaton variables (e.g., "varX = varY + 1; outputVar = 'done'").
     * Statements are often separated by semicolons.
     *
     * @param code The string containing action statements to execute.
     * @param automaton A pointer to the MooreAutomaton instance whose variables
     *                  or state might be modified by the actions.
     */
    static void executeAction(const std::string& code, MooreAutomaton* automaton);

private:
    /**
     * @brief Evaluates an arithmetic or variable expression to an integer value.
     *
     * This helper function likely handles parsing and calculating the value of
     * expressions that might involve numbers, automaton variables, and arithmetic operators.
     *
     * @param expr The arithmetic expression string (e.g., "varA + 5", "elapsed()").
     * @param automaton A pointer to the MooreAutomaton instance for variable lookups.
     * @return The integer result of the expression evaluation.
     * @throws std::runtime_error or similar if the expression is invalid or a variable is not found.
     */
    static int evaluateExpression(const std::string& expr, MooreAutomaton* automaton);

    /**
     * @brief Evaluates a simple (non-compound) condition.
     *
     * A simple condition is typically a comparison between two expressions
     * (e.g., "varA > 10", "elapsed() == 2000").
     *
     * @param expr The simple condition string to evaluate.
     * @param automaton A pointer to the MooreAutomaton instance for context.
     * @return True if the simple condition is met, false otherwise.
     */
    static bool evaluateSimpleCondition(const std::string& expr, MooreAutomaton* automaton);

    /**
     * @brief Executes a single line of action code (e.g., an assignment statement).
     *
     * This is a helper for `executeAction`, processing one statement at a time.
     *
     * @param line The single action statement string (e.g., "varX = 100").
     * @param automaton A pointer to the MooreAutomaton instance whose state/variables
     *                  are affected.
     */
    static void executeLine(const std::string& line, MooreAutomaton* automaton);

    /**
     * @brief Splits a block of code (multiple statements) into individual statements.
     *
     * Typically, statements are delimited by semicolons. This function
     * parses the input string and returns a vector of single statement strings.
     *
     * @param code The block of code containing one or more statements.
     * @return A `std::vector<std::string>`, where each element is an individual statement.
     */
    static std::vector<std::string> SplitStatements(const std::string& code);
};

#endif // CONDITION_EVALUATOR_H