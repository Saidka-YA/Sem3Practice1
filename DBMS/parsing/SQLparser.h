#pragma once

#include <cstddef>
#include <string>
#include <cctype>
#include <iostream>
#include "../struct/Vector.hpp"
#include "../SQL/SQL.h"

using namespace std;

class SQLParser {
private:
    enum class TokenKind {
        Word,
        String,
        Symbol
    };

    struct Token {
        TokenKind kind;
        string text;
    };

    SQLcommands& sql;
    Vector<Token> tokens;
    size_t position = 0;

    bool tokenize(const string& input);
    bool takeKeyword(const string& keyword);
    bool takeSymbol(char symbol);
    bool takeText(TokenKind kind, string& text);
    bool readList(TokenKind kind, Vector<string>& values);
    bool readWhere(WhereClause& where);
    bool atEnd();

    bool parseInsert(ostream& output);
    bool parseSelect(ostream& output);
    bool parseDelete(ostream& output);
    bool parseUpdate(ostream& output);

public:
    explicit SQLParser(SQLcommands& sql) : sql(sql) {}
    bool execute(const string& input, ostream& output);
};
