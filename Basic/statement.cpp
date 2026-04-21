/*
 * File: statement.cpp
 * -------------------
 * Implementation of the Statement class hierarchy.  Each subclass
 * represents a single program-mode BASIC statement.
 */

#include "statement.hpp"

#include <iostream>
#include <string>

/* ---------- helper: token validation ---------- */

static bool isKeyword(const std::string &s) {
    return s == "REM" || s == "LET" || s == "PRINT" || s == "INPUT" ||
           s == "END" || s == "GOTO" || s == "IF" || s == "THEN" ||
           s == "RUN" || s == "LIST" || s == "CLEAR" || s == "QUIT" ||
           s == "HELP";
}

static bool isValidIdentifier(const std::string &s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isalnum(static_cast<unsigned char>(c))) return false;
    }
    if (isKeyword(s)) return false;
    return true;
}

static int parseLineNumberToken(TokenScanner &scanner) {
    if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
    std::string tok = scanner.nextToken();
    if (scanner.getTokenType(tok) != NUMBER) error("SYNTAX ERROR");
    for (char c : tok) {
        if (!isdigit(static_cast<unsigned char>(c))) error("SYNTAX ERROR");
    }
    if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
    return stringToInteger(tok);
}

/* ---------- Statement base ---------- */

Statement::Statement() = default;
Statement::~Statement() = default;

/* ---------- REM ---------- */

RemStatement::RemStatement() {}
RemStatement::~RemStatement() {}
void RemStatement::execute(EvalState &state, Program &program) {
    /* no-op */
}

/* ---------- LET ---------- */

LetStatement::LetStatement(const std::string &v, Expression *e)
    : var(v), exp(e) {}

LetStatement::~LetStatement() {
    delete exp;
}

void LetStatement::execute(EvalState &state, Program &program) {
    int val = exp->eval(state);
    state.setValue(var, val);
}

/* ---------- PRINT ---------- */

PrintStatement::PrintStatement(Expression *e) : exp(e) {}
PrintStatement::~PrintStatement() { delete exp; }

void PrintStatement::execute(EvalState &state, Program &program) {
    int val = exp->eval(state);
    std::cout << val << std::endl;
}

/* ---------- INPUT ---------- */

InputStatement::InputStatement(const std::string &v) : var(v) {}
InputStatement::~InputStatement() {}

void InputStatement::execute(EvalState &state, Program &program) {
    while (true) {
        std::cout << " ? ";
        std::cout.flush();
        std::string line;
        if (!std::getline(std::cin, line)) {
            error("INVALID NUMBER");
        }
        // Try to parse as signed integer
        size_t i = 0;
        bool neg = false;
        if (i < line.size() && (line[i] == '-' || line[i] == '+')) {
            if (line[i] == '-') neg = true;
            ++i;
        }
        if (i >= line.size()) {
            std::cout << "INVALID NUMBER" << std::endl;
            continue;
        }
        bool ok = true;
        for (size_t j = i; j < line.size(); ++j) {
            if (!isdigit(static_cast<unsigned char>(line[j]))) {
                ok = false;
                break;
            }
        }
        if (!ok) {
            std::cout << "INVALID NUMBER" << std::endl;
            continue;
        }
        try {
            long long v = 0;
            for (size_t j = i; j < line.size(); ++j) {
                v = v * 10 + (line[j] - '0');
                if (v > 2147483648LL) { ok = false; break; }
            }
            if (!ok) {
                std::cout << "INVALID NUMBER" << std::endl;
                continue;
            }
            if (neg) v = -v;
            if (v > 2147483647LL || v < -2147483648LL) {
                std::cout << "INVALID NUMBER" << std::endl;
                continue;
            }
            state.setValue(var, static_cast<int>(v));
            return;
        } catch (...) {
            std::cout << "INVALID NUMBER" << std::endl;
            continue;
        }
    }
}

/* ---------- END ---------- */

EndStatement::EndStatement() {}
EndStatement::~EndStatement() {}
void EndStatement::execute(EvalState &state, Program &program) {
    throw EndSignal();
}

/* ---------- GOTO ---------- */

GotoStatement::GotoStatement(int l) : line(l) {}
GotoStatement::~GotoStatement() {}

void GotoStatement::execute(EvalState &state, Program &program) {
    throw GotoSignal(line);
}

/* ---------- IF ---------- */

IfStatement::IfStatement(Expression *l, const std::string &o, Expression *r, int ln)
    : lhs(l), op(o), rhs(r), line(ln) {}

IfStatement::~IfStatement() {
    delete lhs;
    delete rhs;
}

void IfStatement::execute(EvalState &state, Program &program) {
    int a = lhs->eval(state);
    int b = rhs->eval(state);
    bool cond = false;
    if (op == "=") cond = (a == b);
    else if (op == "<") cond = (a < b);
    else if (op == ">") cond = (a > b);
    else error("SYNTAX ERROR");
    if (cond) throw GotoSignal(line);
}

/* ---------- parseStatement ---------- */

/*
 * Builds the remaining expression from the current scanner position
 * and enforces that no extra tokens remain.
 */
static Expression *parseFullExpression(TokenScanner &scanner) {
    if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
    Expression *exp = nullptr;
    try {
        exp = readE(scanner);
    } catch (ErrorException &) {
        delete exp;
        error("SYNTAX ERROR");
    }
    if (scanner.hasMoreTokens()) {
        delete exp;
        error("SYNTAX ERROR");
    }
    return exp;
}

Statement *parseStatement(TokenScanner &scanner) {
    if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
    std::string cmd = scanner.nextToken();

    if (cmd == "REM") {
        // Consume rest of the line; contents are ignored.
        while (scanner.hasMoreTokens()) scanner.nextToken();
        return new RemStatement();
    }

    if (cmd == "LET") {
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string var = scanner.nextToken();
        if (!isValidIdentifier(var)) error("SYNTAX ERROR");
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string eq = scanner.nextToken();
        if (eq != "=") error("SYNTAX ERROR");
        Expression *exp = parseFullExpression(scanner);
        return new LetStatement(var, exp);
    }

    if (cmd == "PRINT") {
        Expression *exp = parseFullExpression(scanner);
        return new PrintStatement(exp);
    }

    if (cmd == "INPUT") {
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string var = scanner.nextToken();
        if (!isValidIdentifier(var)) error("SYNTAX ERROR");
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        return new InputStatement(var);
    }

    if (cmd == "END") {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
        return new EndStatement();
    }

    if (cmd == "GOTO") {
        int line = parseLineNumberToken(scanner);
        return new GotoStatement(line);
    }

    if (cmd == "IF") {
        // Parse lhs expression up to a comparison operator, then op, rhs, THEN, line.
        // The tokenScanner treats =, <, > as single-character operators.  We parse
        // tokens manually: read tokens building an expression string up to the first
        // top-level comparison operator.
        // Strategy: collect tokens into two sides, splitting on the first =, <, or >
        // that is not inside parentheses.
        std::string lhsStr, rhsStr, op;
        int paren = 0;
        bool foundOp = false;
        std::string buf;
        while (scanner.hasMoreTokens()) {
            std::string tok = scanner.nextToken();
            if (!foundOp) {
                if (paren == 0 && (tok == "=" || tok == "<" || tok == ">")) {
                    op = tok;
                    foundOp = true;
                    continue;
                }
                if (tok == "(") paren++;
                else if (tok == ")") paren--;
                if (!lhsStr.empty()) lhsStr += " ";
                lhsStr += tok;
            } else {
                if (tok == "THEN") {
                    // consume THEN and line
                    int line = parseLineNumberToken(scanner);
                    if (lhsStr.empty() || rhsStr.empty())
                        error("SYNTAX ERROR");
                    TokenScanner sl, sr;
                    sl.ignoreWhitespace();
                    sl.scanNumbers();
                    sl.setInput(lhsStr);
                    Expression *le = nullptr;
                    try {
                        le = parseExp(sl);
                    } catch (ErrorException &) {
                        delete le;
                        error("SYNTAX ERROR");
                    }
                    sr.ignoreWhitespace();
                    sr.scanNumbers();
                    sr.setInput(rhsStr);
                    Expression *re = nullptr;
                    try {
                        re = parseExp(sr);
                    } catch (ErrorException &) {
                        delete le;
                        delete re;
                        error("SYNTAX ERROR");
                    }
                    return new IfStatement(le, op, re, line);
                }
                if (!rhsStr.empty()) rhsStr += " ";
                rhsStr += tok;
            }
        }
        error("SYNTAX ERROR");
    }

    error("SYNTAX ERROR");
    return nullptr; /* unreachable */
}
