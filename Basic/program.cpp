/*
 * File: program.cpp
 * -----------------
 * Implementation of the Program class that stores a BASIC program
 * as a collection of numbered source lines and parsed statements.
 */

#include "program.hpp"
#include "statement.hpp"
#include "Utils/error.hpp"

Program::Program() = default;

Program::~Program() {
    clear();
}

void Program::clear() {
    for (auto &kv : lines) {
        if (kv.second.parsed) {
            delete kv.second.parsed;
            kv.second.parsed = nullptr;
        }
    }
    lines.clear();
}

void Program::addSourceLine(int lineNumber, const std::string &line) {
    auto it = lines.find(lineNumber);
    if (it != lines.end()) {
        if (it->second.parsed) {
            delete it->second.parsed;
            it->second.parsed = nullptr;
        }
        it->second.source = line;
    } else {
        LineEntry entry;
        entry.source = line;
        entry.parsed = nullptr;
        lines[lineNumber] = entry;
    }
}

void Program::removeSourceLine(int lineNumber) {
    auto it = lines.find(lineNumber);
    if (it == lines.end()) return;
    if (it->second.parsed) {
        delete it->second.parsed;
        it->second.parsed = nullptr;
    }
    lines.erase(it);
}

std::string Program::getSourceLine(int lineNumber) {
    auto it = lines.find(lineNumber);
    if (it == lines.end()) return "";
    return it->second.source;
}

void Program::setParsedStatement(int lineNumber, Statement *stmt) {
    auto it = lines.find(lineNumber);
    if (it == lines.end()) {
        error("SYNTAX ERROR");
    }
    if (it->second.parsed) {
        delete it->second.parsed;
    }
    it->second.parsed = stmt;
}

Statement *Program::getParsedStatement(int lineNumber) {
    auto it = lines.find(lineNumber);
    if (it == lines.end()) return nullptr;
    return it->second.parsed;
}

int Program::getFirstLineNumber() {
    if (lines.empty()) return -1;
    return lines.begin()->first;
}

int Program::getNextLineNumber(int lineNumber) {
    auto it = lines.upper_bound(lineNumber);
    if (it == lines.end()) return -1;
    return it->first;
}

bool Program::hasLine(int lineNumber) const {
    return lines.find(lineNumber) != lines.end();
}
