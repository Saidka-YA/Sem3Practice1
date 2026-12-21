#include "SQLparser.h"
#include <stdexcept>

bool SQLParser::tokenize(const string& input) {
    tokens.Clear();
    position = 0;

    const string symbols = "(),=";
    size_t i = 0;

    while (i < input.size()) {
        char ch = input[i];

        if (isspace(static_cast<unsigned char>(ch))) {
            i++;
            continue;
        }

        if (symbols.find(ch) != string::npos) {
            tokens.pushBack(Token{TokenKind::Symbol, string(1, ch)});
            i++;
            continue;
        }

        if (ch == '\'') {
            string value;
            bool closed = false;
            i++;

            while (i < input.size()) {
                if (input[i] != '\'') {
                    value += input[i];
                    i++;
                } else if (i + 1 < input.size() && input[i + 1] == '\'') {
                    value += '\'';
                    i += 2;
                } else {
                    i++;
                    closed = true;
                    break;
                }
            }

            if (!closed) {
                return false;
            }

            tokens.pushBack(Token{TokenKind::String, value});
            continue;
        }

        size_t start = i;
        while (i < input.size() && !isspace(static_cast<unsigned char>(input[i])) &&
               symbols.find(input[i]) == string::npos && input[i] != '\'') {
            i++;
        }

        tokens.pushBack(Token{TokenKind::Word, input.substr(start, i - start)});
    }

    return true;
}

bool SQLParser::takeKeyword(const string& keyword) {
    if (position >= tokens.Size() || tokens[position].kind != TokenKind::Word) {
        return false;
    }

    const string& text = tokens[position].text;
    if (text.size() != keyword.size()) {
        return false;
    }

    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] != keyword[i]) {
            return false;
        }
    }

    position++;
    return true;
}

bool SQLParser::takeSymbol(char symbol) {
    if (position >= tokens.Size() || tokens[position].kind != TokenKind::Symbol ||
        tokens[position].text[0] != symbol) {
        return false;
    }

    position++;
    return true;
}

bool SQLParser::takeText(TokenKind kind, string& text) {
    if (position >= tokens.Size() || tokens[position].kind != kind) {
        return false;
    }

    text = tokens[position].text;
    position++;
    return true;
}

bool SQLParser::readList(TokenKind kind, Vector<string>& values) {
    do {
        string value;
        if (!takeText(kind, value)) {
            return false;
        }

        values.pushBack(value);
    } while (takeSymbol(','));

    return true;
}

bool SQLParser::readWhere(WhereClause& where) {
    do {
        Vector<Condition> group;

        do {
            Condition condition;
            if (!takeText(TokenKind::Word, condition.columnName) || !takeSymbol('=')) {
                return false;
            }

            if (takeText(TokenKind::String, condition.expectedValue)) {
                condition.expectedIsColumn = false;
            } else if (takeText(TokenKind::Word, condition.expectedValue)) {
                condition.expectedIsColumn = true;
            } else {
                return false;
            }

            group.pushBack(condition);
        } while (takeKeyword("AND"));

        where.groups.pushBack(group);
    } while (takeKeyword("OR"));

    return true;
}

bool SQLParser::atEnd() {
    return position == tokens.Size();
}

bool SQLParser::parseInsert(ostream& output) {
    string tableName;
    Vector<string> values;

    if (!takeKeyword("INTO") || !takeText(TokenKind::Word, tableName) || !takeKeyword("VALUES") ||
        !takeSymbol('(') || !readList(TokenKind::String, values) || !takeSymbol(')') || !atEnd()) {
        throw runtime_error("ERROR: expected INSERT INTO <table> VALUES ('value', ...)");
    }

    for (size_t i = 0; i < values.Size(); i++) {
        if (values[i].find_first_of("\r\n") != string::npos) {
            throw runtime_error ("ERROR: INSERT value " + to_string(i + 1) + " contains a newline");
        }
    }

    return sql.insert(tableName, values, output);
}

bool SQLParser::parseUpdate(ostream& output) {
    string tableName;
    WhereClause where;
    Vector<string> columns;
    Vector<string> values;

    if (!takeText(TokenKind::Word, tableName) || !takeKeyword("SET")) {
        throw runtime_error("ERROR: UPDATE expected table name and SET");
    }

    do {
        string kostil;
        if (!takeText(TokenKind::Word, kostil) || !takeSymbol('=')) {
            throw runtime_error("ERROR: UPDATE expected column = 'value'");
        }
        columns.pushBack(kostil);

        if (!takeText(TokenKind::String, kostil)) {
            throw runtime_error("ERROR: UPDATE expected quoted value");
        }
        values.pushBack(kostil);
    } while (takeSymbol(','));

    if (!takeKeyword("WHERE")) {
        throw runtime_error("ERROR: UPDATE requires a WHERE clause");
    }
    if (!readWhere(where) || !atEnd()) {
        throw runtime_error("ERROR: UPDATE invalid WHERE clause");
    }

    return sql.update(tableName, columns, values, where, output);
}

bool SQLParser::parseSelect(ostream& output) {
    Vector<string> columns;
    Vector<string> tables;
    WhereClause where;

    if (!readList(TokenKind::Word, columns) || !takeKeyword("FROM") || !readList(TokenKind::Word, tables)) {
        throw runtime_error("ERROR: expected SELECT <columns> FROM <tables> [WHERE <condition>]");
    }

    bool hasWhere = takeKeyword("WHERE");
    if ((hasWhere && !readWhere(where)) || !atEnd()) {
        throw runtime_error("ERROR: invalid SELECT WHERE clause or unexpected text after table list");
    }

    return sql.select(tables, where, columns, output);
}

bool SQLParser::parseDelete(ostream& output) {
    string tableName;
    WhereClause where;

    if (!takeKeyword("FROM") || !takeText(TokenKind::Word, tableName) || !takeKeyword("WHERE") ||
        !readWhere(where) || !atEnd()) {
        throw runtime_error("ERROR: expected DELETE FROM <table> WHERE <condition>");
    }

    const string prefix = tableName + ".";
    for (size_t i = 0; i < where.groups.Size(); i++) {
        for (size_t j = 0; j < where.groups[i].Size(); j++) {
            string& column = where.groups[i][j].columnName;
            if (column.compare(0, prefix.size(), prefix) == 0) {
                column.erase(0, prefix.size());
            }
            if (where.groups[i][j].expectedIsColumn) {
                string& rightColumn = where.groups[i][j].expectedValue;
                if (rightColumn.compare(0, prefix.size(), prefix) == 0) {
                    rightColumn.erase(0, prefix.size());
                }
            }
        }
    }

    return sql.DELETE(tableName, where, output);
}

bool SQLParser::execute(const string& input, ostream& output) {
    if (!tokenize(input)) {
        throw runtime_error("ERROR: string literal is missing a closing single quote");
    }

    if (takeKeyword("INSERT")) {
        return parseInsert(output);
    }
    if (takeKeyword("SELECT")) {
        return parseSelect(output);
    }
    if (takeKeyword("DELETE")) {
        return parseDelete(output);
    }
    if (takeKeyword("UPDATE")) {
        return parseUpdate(output);
    }

    throw runtime_error("ERROR: unknown command; expected SELECT, INSERT, UPDATE, or DELETE");
}

