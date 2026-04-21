/*
 * File: program.h
 * ---------------
 * This interface exports a Program class for storing a BASIC
 * program.
 */

#ifndef _program_h
#define _program_h

#include <string>
#include <map>

class Statement;

/*
 * This class stores the lines in a BASIC program.  Each line
 * in the program is stored in order according to its line number.
 * Moreover, each line in the program is associated with two
 * components:
 *
 * 1. The source line, which is the complete line (including the
 *    line number) that was entered by the user.
 *
 * 2. The parsed representation of that statement, which is a
 *    pointer to a Statement.
 */

class Program {

public:

    Program();

    ~Program();

    void clear();

    void addSourceLine(int lineNumber, const std::string& line);

    void removeSourceLine(int lineNumber);

    std::string getSourceLine(int lineNumber);

    void setParsedStatement(int lineNumber, Statement *stmt);

    Statement *getParsedStatement(int lineNumber);

    int getFirstLineNumber();

    int getNextLineNumber(int lineNumber);

    /*
     * Method: hasLine
     * Returns true if the specified line number exists in the program.
     */
    bool hasLine(int lineNumber) const;

private:

    struct LineEntry {
        std::string source;
        Statement *parsed;
    };

    std::map<int, LineEntry> lines;
};

#endif
