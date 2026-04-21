/**
 * @file ConditionEvaluator.cpp
 * @brief Implements the ConditionEvaluator class for evaluating conditions in Moore automata.
 * @author Tomáš Boudný (xboudn05), Sofiia Kucherenko (xkucer0v)
 */

#include "ConditionEvaluator.h"
#include <iostream> // Make sure iostream is included for std::cout/cerr

/// <summary>
/// Evaluates the condition expression.
/// </summary>
/// <param name="expr">Expression</param>
/// <param name="automaton">Automaton</param>
bool ConditionEvaluator::evaluateCondition(const std::string& expr, MooreAutomaton* automaton) {
    std::cout << "ConditionEvaluator::evaluateCondition: Entry with expr = '" << expr << "'" << std::endl;
	if (expr.empty()) {
        std::cout << "ConditionEvaluator::evaluateCondition: Expression is empty, returning TRUE." << std::endl;
		return true;
	}
    bool result = evaluateSimpleCondition(expr, automaton);
    std::cout << "ConditionEvaluator::evaluateCondition: Result for '" << expr << "' is " << (result ? "TRUE" : "FALSE") << std::endl;
	return result;
}

/// <summary>
/// Evaluetes a simple condition expression.
/// </summary>
/// <param name="expr">Expression</param>
/// <param name="automaton">Automaton</param>
bool ConditionEvaluator::evaluateSimpleCondition(const std::string& expr, MooreAutomaton* automaton) {
	std::cout << "ConditionEvaluator::evaluateSimpleCondition: Evaluating simple condition '" << expr << "'" << std::endl;
	// Defined("x").
	std::regex defRegex(R"(defined\(\"(\w+)\"\))");
	std::smatch matchDef;
	if (std::regex_match(expr, matchDef, defRegex)) {
		std::string varName = matchDef[1];
        bool isDefined = automaton->getVariables().count(varName) > 0;
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: defined(\"" << varName << "\") result: " << (isDefined ? "TRUE" : "FALSE") << std::endl;
		return isDefined;
	}

	std::string trimmed = expr;
	trimmed.erase(0, trimmed.find_first_not_of(" \t"));
	trimmed.erase(trimmed.find_last_not_of(" \t") + 1);
    std::cout << "ConditionEvaluator::evaluateSimpleCondition: Trimmed expression: '" << trimmed << "'" << std::endl;


	// AND.
	size_t andPos = trimmed.find("&&");
	if (andPos != std::string::npos) {
        std::string leftAnd = trimmed.substr(0, andPos);
        std::string rightAnd = trimmed.substr(andPos + 2);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Found AND. Left: '" << leftAnd << "', Right: '" << rightAnd << "'" << std::endl;
		bool leftResult = evaluateSimpleCondition(leftAnd, automaton);
        if (!leftResult) { // Short-circuit
            std::cout << "ConditionEvaluator::evaluateSimpleCondition: AND short-circuit, left was false." << std::endl;
            return false;
        }
        bool rightResult = evaluateSimpleCondition(rightAnd, automaton);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: AND final result: " << (leftResult && rightResult ? "TRUE" : "FALSE") << std::endl;
        return leftResult && rightResult;
	}

	// OR.
	size_t orPos = trimmed.find("||");
	if (orPos != std::string::npos) {
		std::string leftOr = trimmed.substr(0, orPos);
        std::string rightOr = trimmed.substr(orPos + 2);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Found OR. Left: '" << leftOr << "', Right: '" << rightOr << "'" << std::endl;
        bool leftResult = evaluateSimpleCondition(leftOr, automaton);
        if (leftResult) { // Short-circuit
             std::cout << "ConditionEvaluator::evaluateSimpleCondition: OR short-circuit, left was true." << std::endl;
            return true;
        }
        bool rightResult = evaluateSimpleCondition(rightOr, automaton);
         std::cout << "ConditionEvaluator::evaluateSimpleCondition: OR final result: " << (leftResult || rightResult ? "TRUE" : "FALSE") << std::endl;
        return leftResult || rightResult;
	}

	// NOT.
	if (!trimmed.empty() && trimmed[0] == '!') { // Added !trimmed.empty() check
        std::string notExpr = trimmed.substr(1);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Found NOT. Expression: '" << notExpr << "'" << std::endl;
		bool result = !evaluateSimpleCondition(notExpr, automaton);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: NOT result: " << (result ? "TRUE" : "FALSE") << std::endl;
        return result;
	}

	// Comparison.
	std::regex compRegex(R"(\s*(.+?)\s*(==|!=|>=|<=|>|<)\s*(.+?)\s*)");
	std::smatch match;

	if (std::regex_match(trimmed, match, compRegex)) {
        std::string leftExprStr = match[1].str();
        std::string op = match[2].str();
        std::string rightExprStr = match[3].str();
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Comparison found: LeftExpr='" << leftExprStr << "', Op='" << op << "', RightExpr='" << rightExprStr << "'" << std::endl;

		int left = evaluateExpression(leftExprStr, automaton);
		int right = evaluateExpression(rightExprStr, automaton);
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Evaluated Comparison: LeftVal=" << left << ", Op='" << op << "', RightVal=" << right << std::endl;
        bool compResult;
		if (op == "==") compResult = (left == right);
		else if (op == "!=") compResult = (left != right);
		else if (op == ">=") compResult = (left >= right);
		else if (op == "<=") compResult = (left <= right);
		else if (op == ">")  compResult = (left > right);
		else if (op == "<")  compResult = (left < right);
        else {
            std::cerr << "ConditionEvaluator::evaluateSimpleCondition: Unknown comparison operator '" << op << "'" << std::endl;
            return false; // Should not happen with the regex
        }
        std::cout << "ConditionEvaluator::evaluateSimpleCondition: Comparison result: " << (compResult ? "TRUE" : "FALSE") << std::endl;
        return compResult;
	}

    std::cout << "ConditionEvaluator::evaluateSimpleCondition: No logical/comparison operator found. Evaluating as boolean expression: '" << trimmed << "'" << std::endl;
	bool finalBoolResult = (evaluateExpression(trimmed, automaton) != 0);
    std::cout << "ConditionEvaluator::evaluateSimpleCondition: Final boolean expression result: " << (finalBoolResult ? "TRUE" : "FALSE") << std::endl;
    return finalBoolResult;
}

/// <summary>
/// Evaluates an expression.
/// </summary>
/// <param name="expr">Expression</param>
/// <param name="automaton">Automaton</param>
int ConditionEvaluator::evaluateExpression(const std::string& expr, MooreAutomaton* automaton) {
    std::cout << "ConditionEvaluator::evaluateExpression: Evaluating arithmetic/value expression '" << expr << "'" << std::endl;
	std::string trimmed = expr;
	trimmed.erase(0, trimmed.find_first_not_of(" \t"));
	trimmed.erase(trimmed.find_last_not_of(" \t") + 1);
    std::cout << "ConditionEvaluator::evaluateExpression: Trimmed arithmetic expression: '" << trimmed << "'" << std::endl;

	// Elapsed.
	if (trimmed == "elapsed()") {
        int elapsedVal = automaton->elapsed();
        std::cout << "ConditionEvaluator::evaluateExpression: elapsed() result: " << elapsedVal << std::endl;
		return elapsedVal;
	}

	// valueof.
	std::regex valRegex(R"(valueof\(\"(\w+)\"\))");
	std::smatch match; // Re-declare smatch for local scope if needed, or ensure it's clear

	if (std::regex_match(trimmed, match, valRegex)) {
		std::string varName = match[1].str();
		std::string varValue = automaton->getInputValue(varName);
		std::cout << "ConditionEvaluator::evaluateExpression: valueof(\"" << varName << "\") resolved to string: \"" << varValue << "\"" << std::endl;
		try {
			if (varValue.empty()) {
                std::cerr << "ConditionEvaluator::evaluateExpression: valueof(\"" << varName << "\") - value is empty! Returning 0." << std::endl;
                return 0;
            }
			int result = std::stoi(varValue);
            std::cout << "ConditionEvaluator::evaluateExpression: valueof(\"" << varName << "\") std::stoi result: " << result << std::endl;
			return result;
		} catch (const std::invalid_argument& ia) {
			std::cerr << "ConditionEvaluator::evaluateExpression: Error converting valueof(\"" << varName << "\") = \"" << varValue << "\" to int (invalid_argument): " << ia.what() << std::endl;
			return 0;
		} catch (const std::out_of_range& oor) {
            std::cerr << "ConditionEvaluator::evaluateExpression: Error converting valueof(\"" << varName << "\") = \"" << varValue << "\" to int (out_of_range): " << oor.what() << std::endl;
            return 0;
        }
	}

	// atoi(valueof).
	std::regex atoiRegex(R"(atoi\(valueof\(\"(\w+)\"\)\))");
    // match is already declared if you are C++17, otherwise re-declare: std::smatch atoiMatch;
	if (std::regex_match(trimmed, match, atoiRegex)) { // or use atoiMatch
		std::string varName = match[1].str();
		std::string varValue = automaton->getInputValue(varName);
		std::cout << "ConditionEvaluator::evaluateExpression: atoi(valueof(\"" << varName << "\")) processing string value: \"" << varValue << "\"" << std::endl;
		try {
			if (varValue.empty()) {
                std::cerr << "ConditionEvaluator::evaluateExpression: atoi(valueof(\"" << varName << "\")) - value is empty! Returning 0." << std::endl;
                return 0;
            }
			int result = std::stoi(varValue);
            std::cout << "ConditionEvaluator::evaluateExpression: atoi(valueof(\"" << varName << "\")) std::stoi result: " << result << std::endl;
			return result;
		} catch (const std::invalid_argument& ia) {
			std::cerr << "ConditionEvaluator::evaluateExpression: Error in atoi(valueof(\"" << varName << "\")) with value \"" << varValue << "\" (invalid_argument): " << ia.what() << std::endl;
			return 0;
		} catch (const std::out_of_range& oor) {
            std::cerr << "ConditionEvaluator::evaluateExpression: Error in atoi(valueof(\"" << varName << "\")) with value \"" << varValue << "\" (out_of_range): " << oor.what() << std::endl;
            return 0;
        }
	}

	// Variable.
	if (automaton->getVariables().count(trimmed)) {
        int varAsInt = automaton->getVariableAsInt(trimmed); // Assumes getVariableAsInt also does stoi
        std::cout << "ConditionEvaluator::evaluateExpression: Variable '" << trimmed << "' resolved to int: " << varAsInt << std::endl;
		return varAsInt;
	}

	// Arithmetic expression.
	std::regex arithRegex(R"((.+)([\+\-\*/])(.+))");
    // match already declared: std::smatch arithMatch;
	if (std::regex_match(trimmed, match, arithRegex)) { // or arithMatch
        std::string leftArithStr = match[1].str();
        std::string opArith = match[2].str();
        std::string rightArithStr = match[3].str();
        std::cout << "ConditionEvaluator::evaluateExpression: Arithmetic found: Left='" << leftArithStr << "', Op='" << opArith << "', Right='" << rightArithStr << "'" << std::endl;
		int left = evaluateExpression(leftArithStr, automaton);
		int right = evaluateExpression(rightArithStr, automaton);
        std::cout << "ConditionEvaluator::evaluateExpression: Evaluated arithmetic: LeftVal=" << left << ", Op='" << opArith << "', RightVal=" << right << std::endl;
        int arithResult;
		if (opArith == "+") arithResult = left + right;
		else if (opArith == "-") arithResult = left - right;
		else if (opArith == "*") arithResult = left * right;
		else if (opArith == "/") arithResult = (right != 0 ? left / right : 0); // Avoid division by zero
        else {
             std::cerr << "ConditionEvaluator::evaluateExpression: Unknown arithmetic operator '" << opArith << "'" << std::endl;
            return 0; // Should not happen
        }
        std::cout << "ConditionEvaluator::evaluateExpression: Arithmetic result: " << arithResult << std::endl;
        return arithResult;
	}

	// Number.
	try {
		int numResult = std::stoi(trimmed);
        std::cout << "ConditionEvaluator::evaluateExpression: Parsed as plain number: " << numResult << std::endl;
		return numResult;
	}
	catch (...) {
        std::cout << "ConditionEvaluator::evaluateExpression: Could not parse '" << trimmed << "' as a number or known expression, returning 0." << std::endl;
		return 0; // Default if not a known pattern or number
	}
}


void ConditionEvaluator::executeAction(const std::string& code, MooreAutomaton* automaton) {
	std::string content = code;
    std::cout << "ConditionEvaluator::executeAction: Executing action code '" << code << "'" << std::endl;

	// Remove braces.
	if (!content.empty() && content.front() == '{') content.erase(0, 1);
	if (!content.empty() && content.back() == '}') content.pop_back();

	std::vector<std::string> statements = SplitStatements(content);

	for (const std::string& stmt : statements) {
		std::string trimmed_stmt = stmt; // Use a different variable name
		trimmed_stmt.erase(0, trimmed_stmt.find_first_not_of(" \t\n\r"));
		trimmed_stmt.erase(trimmed_stmt.find_last_not_of(" \t\n\r") + 1);

		if (!trimmed_stmt.empty()) {
            std::cout << "ConditionEvaluator::executeAction: Executing statement: '" << trimmed_stmt << "'" << std::endl;
			executeLine(trimmed_stmt, automaton);
		}
	}
}

std::vector<std::string> ConditionEvaluator::SplitStatements(const std::string& code) {
    // This function seems fine, no logging needed for now unless suspected
	std::vector<std::string> result;
	std::string current;
	int braceDepth = 0;

	for (size_t i = 0; i < code.length(); ++i) {
		char c = code[i];
		current += c;

		if (c == '{') braceDepth++;
		else if (c == '}') braceDepth--;

		if (c == ';' && braceDepth == 0) {
			if (!current.empty() && current.back() == ';') { // Check if last char is indeed ';'
                current.pop_back();
            }
			result.push_back(current);
			current.clear();
		}
	}

	if (!current.empty()) {
		result.push_back(current);
	}

	return result;
}

void ConditionEvaluator::executeLine(const std::string& line, MooreAutomaton* automaton) {
    std::cout << "ConditionEvaluator::executeLine: Executing line '" << line << "'" << std::endl;
	// output("x", value).
	if (line.rfind("output(", 0) == 0) {
		std::regex outputRegex(R"(^output\(\s*\"(\w+)\"\s*,\s*(.+)\s*\)$)");
		std::smatch match_output; // Use a different smatch variable
		if (std::regex_match(line, match_output, outputRegex)) {
			std::string outName = match_output[1];
			std::string valueExpr = match_output[2];
            std::cout << "ConditionEvaluator::executeLine: output call. Name='" << outName << "', ValueExpr='" << valueExpr << "'" << std::endl;
			int value = evaluateExpression(valueExpr, automaton);
            std::cout << "ConditionEvaluator::executeLine: output call. Evaluated value=" << value << ". Setting variable." << std::endl;
			automaton->setVariable(outName, std::to_string(value)); // Moore outputs are set via variables
            automaton->setOutputValue(outName, std::to_string(value)); // If you have a dedicated setOutputValue
		} else {
            std::cerr << "ConditionEvaluator::executeLine: Malformed output statement: '" << line << "'" << std::endl;
        }
		return;
	}

	// if {condition} {thenBlock} else {elseBlock}.
	// Note: Your current if regex expects if (condition) { then } else { else }.
    // The example in the spec was: if {defined("set_to")} { timeout = ...}
    // Adjust regex if needed, or ensure your action strings use parentheses for condition.
    // Assuming (condition) for now.
	if (line.rfind("if", 0) == 0) {
		// std::regex ifElseRegex(R"(^if\s*\((.+?)\)\s*\{(.*?)\}(?:\s*else\s*\{(.*?)\})?$)"); // Condition in ()
		std::regex ifElseRegex(R"(^if\s*\{(.+?)\}\s*\{(.*?)\}(?:\s*else\s*\{(.*?)\})?$)");
		std::smatch match_if; // Use a different smatch variable
		if (std::regex_match(line, match_if, ifElseRegex)) {
			std::string condition = match_if[1];
			std::string thenBlock = match_if[2];
			std::string elseBlock = match_if[3];
            std::cout << "ConditionEvaluator::executeLine: if statement. Condition='" << condition << "', Then='{" << thenBlock << "}'"
                      << (!elseBlock.empty() ? ", Else='{" + elseBlock + "}'" : "") << std::endl;

			if (evaluateSimpleCondition(condition, automaton)) {
                std::cout << "ConditionEvaluator::executeLine: if condition TRUE. Executing THEN block." << std::endl;
				executeAction("{" + thenBlock + "}", automaton);
			}
			else if (!elseBlock.empty()) {
                std::cout << "ConditionEvaluator::executeLine: if condition FALSE. Executing ELSE block." << std::endl;
				executeAction("{" + elseBlock + "}", automaton);
			} else {
                std::cout << "ConditionEvaluator::executeLine: if condition FALSE. No ELSE block." << std::endl;
            }
			return;
		}
		else {
			std::cerr << "ConditionEvaluator::executeLine: Invalid if statement format: '" << line << "'. Expected 'if (condition) {then} [else {else}]'" << std::endl;
			return;
		}
	}

	// Assign: variable = statement;
	std::regex assignRegex(R"(^(\w+)\s*=\s*(.+)$)");
	std::smatch match_assign; // Use a different smatch variable
	if (std::regex_match(line, match_assign, assignRegex)) {
		std::string varName = match_assign[1];
		std::string expr = match_assign[2];
        std::cout << "ConditionEvaluator::executeLine: Assignment. Variable='" << varName << "', Expression='" << expr << "'" << std::endl;
		int value = evaluateExpression(expr, automaton);
        std::cout << "ConditionEvaluator::executeLine: Assignment. Evaluated value=" << value << ". Setting variable." << std::endl;
		automaton->setVariable(varName, std::to_string(value));
		return;
	}

	std::cerr << "ConditionEvaluator::executeLine: Unknown statement or syntax error: '" << line << "'\n";
}