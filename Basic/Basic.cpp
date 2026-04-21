/*
 * File: Basic.cpp
 * ---------------
 * Top-level driver for the Minimal BASIC interpreter.  Reads a line
 * from standard input, dispatches to either a direct (immediate-mode)
 * command or stores a numbered source line, and loops until QUIT is
 * encountered.
 */

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>

#include "exp.hpp"
#include "parser.hpp"
#include "program.hpp"
#include "statement.hpp"
#include "Utils/error.hpp"
#include "Utils/tokenScanner.hpp"
#include "Utils/strlib.hpp"

/* Forward declarations */

static void processLine(std::string line, Program &program, EvalState &state);
static void runProgram(Program &program, EvalState &state);
static void listProgram(Program &program);
static bool isAllDigits(const std::string &s);
static Statement *parseImmediateProgramStatement(const std::string &text);

int main() {
    EvalState state;
    Program program;
    while (true) {
        try {
            std::string input;
            if (!std::getline(std::cin, input)) return 0;
            if (input.empty()) continue;
            processLine(input, program, state);
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
        }
    }
    return 0;
}

/*
 * processLine
 * -----------
 * Determines whether the input is a numbered source line (possibly with
 * body, or alone -- line deletion) or a direct command, and handles it.
 */

static void processLine(std::string line, Program &program, EvalState &state) {
    // Detect a leading line number: run of digits before the first space/end.
    size_t i = 0;
    while (i < line.size() && isdigit(static_cast<unsigned char>(line[i]))) {
        ++i;
    }
    if (i > 0 && (i == line.size() || line[i] == ' ')) {
        // Numbered line.
        std::string numStr = line.substr(0, i);
        int lineNumber = std::atoi(numStr.c_str());
        if (i == line.size()) {
            // "NNN" alone -- remove that line.
            program.removeSourceLine(lineNumber);
            return;
        }
        // Store the source line and attempt to parse the body for correctness.
        std::string body = line.substr(i + 1);
        // Try to parse the body; if syntax error, report and do NOT store.
        Statement *stmt = nullptr;
        try {
            stmt = parseImmediateProgramStatement(body);
        } catch (ErrorException &ex) {
            throw; // propagate to caller which prints the message
        }
        program.addSourceLine(lineNumber, line);
        program.setParsedStatement(lineNumber, stmt);
        return;
    }

    // Direct (immediate) command.
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    if (!scanner.hasMoreTokens()) return;
    std::string cmd = scanner.nextToken();

    if (cmd == "QUIT") {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::exit(0);
    }
    if (cmd == "LIST") {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        listProgram(program);
        return;
    }
    if (cmd == "CLEAR") {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        program.clear();
        state.Clear();
        return;
    }
    if (cmd == "RUN") {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        runProgram(program, state);
        return;
    }
    if (cmd == "HELP") {
        // Optional command: not tested.  Do nothing silently.
        while (scanner.hasMoreTokens()) scanner.nextToken();
        return;
    }
    if (cmd == "LET" || cmd == "PRINT" || cmd == "INPUT" || cmd == "REM" ||
        cmd == "END" || cmd == "GOTO" || cmd == "IF") {
        // Immediate-mode execution of program-mode statements.
        // Rewind the scanner and parse as a program statement, then execute.
        TokenScanner s2;
        s2.ignoreWhitespace();
        s2.scanNumbers();
        s2.setInput(line);
        Statement *stmt = parseStatement(s2);
        try {
            stmt->execute(state, program);
        } catch (EndSignal &) {
            /* END in immediate mode: just stop this command. */
        } catch (GotoSignal &) {
            /* GOTO in immediate mode: no program to jump in. */
        } catch (ErrorException &) {
            delete stmt;
            throw;
        }
        delete stmt;
        return;
    }

    error("SYNTAX ERROR");
}

/*
 * parseImmediateProgramStatement
 * ------------------------------
 * Parses the body of a numbered program line (text after "NNN ")
 * into a Statement*.
 */

static Statement *parseImmediateProgramStatement(const std::string &text) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(text);
    return parseStatement(scanner);
}

/*
 * listProgram
 * -----------
 * Prints every stored source line in ascending line-number order.
 */

static void listProgram(Program &program) {
    int ln = program.getFirstLineNumber();
    while (ln != -1) {
        std::cout << program.getSourceLine(ln) << std::endl;
        ln = program.getNextLineNumber(ln);
    }
}

/*
 * runProgram
 * ----------
 * Executes the stored program starting from its first line.
 * GOTO/IF use GotoSignal for control flow.  END uses EndSignal.
 */

static void runProgram(Program &program, EvalState &state) {
    int ln = program.getFirstLineNumber();
    while (ln != -1) {
        Statement *stmt = program.getParsedStatement(ln);
        if (!stmt) {
            // Shouldn't normally happen — every stored line has a parsed stmt.
            ln = program.getNextLineNumber(ln);
            continue;
        }
        int nextLine = -2; // sentinel: advance normally
        try {
            stmt->execute(state, program);
        } catch (GotoSignal &g) {
            if (!program.hasLine(g.line)) {
                std::cout << "LINE NUMBER ERROR" << std::endl;
                return;
            }
            nextLine = g.line;
        } catch (EndSignal &) {
            return;
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
            return;
        }
        if (nextLine == -2) {
            ln = program.getNextLineNumber(ln);
        } else {
            ln = nextLine;
        }
    }
}

static bool isAllDigits(const std::string &s) {
    if (s.empty()) return false;
    for (char c : s) if (!isdigit(static_cast<unsigned char>(c))) return false;
    return true;
}
