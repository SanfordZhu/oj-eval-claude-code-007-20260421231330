/*
 * File: statement.h
 * -----------------
 * This file defines the Statement abstract type and its concrete
 * subclasses implementing every BASIC program-mode statement.
 */

#ifndef _statement_h
#define _statement_h

#include <string>
#include <sstream>
#include "evalstate.hpp"
#include "exp.hpp"
#include "Utils/tokenScanner.hpp"
#include "program.hpp"
#include "parser.hpp"
#include "Utils/error.hpp"
#include "Utils/strlib.hpp"

class Program;

/*
 * During program execution, statements that alter control flow
 * communicate with the RUN loop by writing into a ProgramContext
 * accessed via EvalState.  We use a simple approach: execute returns
 * through a mutable nextLine value stored in the statement runner.
 *
 * Instead of extending EvalState, we use special Error messages with
 * well-known prefixes is *not* robust. Instead, statements that need
 * to alter flow throw lightweight control exceptions.
 */

class GotoSignal {
public:
    int line;
    GotoSignal(int l) : line(l) {}
};

class EndSignal {
public:
    EndSignal() {}
};

class Statement {
public:
    Statement();
    virtual ~Statement();

    virtual void execute(EvalState &state, Program &program) = 0;
};

/* REM <comment> -- does nothing */
class RemStatement : public Statement {
public:
    RemStatement();
    virtual ~RemStatement();
    virtual void execute(EvalState &state, Program &program);
};

/* LET <var> = <exp> */
class LetStatement : public Statement {
public:
    LetStatement(const std::string &var, Expression *exp);
    virtual ~LetStatement();
    virtual void execute(EvalState &state, Program &program);
private:
    std::string var;
    Expression *exp;
};

/* PRINT <exp> */
class PrintStatement : public Statement {
public:
    PrintStatement(Expression *exp);
    virtual ~PrintStatement();
    virtual void execute(EvalState &state, Program &program);
private:
    Expression *exp;
};

/* INPUT <var> */
class InputStatement : public Statement {
public:
    InputStatement(const std::string &var);
    virtual ~InputStatement();
    virtual void execute(EvalState &state, Program &program);
private:
    std::string var;
};

/* END */
class EndStatement : public Statement {
public:
    EndStatement();
    virtual ~EndStatement();
    virtual void execute(EvalState &state, Program &program);
};

/* GOTO <line> */
class GotoStatement : public Statement {
public:
    GotoStatement(int line);
    virtual ~GotoStatement();
    virtual void execute(EvalState &state, Program &program);
private:
    int line;
};

/* IF <exp1> <op> <exp2> THEN <line> */
class IfStatement : public Statement {
public:
    IfStatement(Expression *lhs, const std::string &op, Expression *rhs, int line);
    virtual ~IfStatement();
    virtual void execute(EvalState &state, Program &program);
private:
    Expression *lhs;
    std::string op;
    Expression *rhs;
    int line;
};

/*
 * Parses a program-mode statement (REM/LET/PRINT/INPUT/END/GOTO/IF)
 * from a TokenScanner that has already been positioned past the line
 * number.  The scanner must have ignoreWhitespace() and scanNumbers()
 * set.  Returns a newly allocated Statement* on success; throws
 * ErrorException("SYNTAX ERROR") otherwise.
 */
Statement *parseStatement(TokenScanner &scanner);

#endif
