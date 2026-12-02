#pragma once
#include "../Configure/Configure.h"
#include "../struct/Vector.hpp"
#include <string>
#include <fstream>

struct Condition {
    string columnName;
    string expectedValue;
    bool expectedIsColumn = false;
};

struct WhereClause {
    Vector<Vector<Condition>> groups;
};

class SQLcommands {
private:
    ConfigureBD& config;
    bool rewriteCSV(const fs::path& pathToTable,const WhereClause& filter,
                    bool& rowsDeleted, const Vector<string>& columnNames);

    void AppendColumnNames(const string& tableName, const string& prefix, Vector<string>& columnNames);
public:
    bool insert(const string& tableName, const Vector<string>& values);
    SQLcommands(ConfigureBD& config) : config(config) {}
    bool DELETE(const string& tableName, const WhereClause& filter);
};


class WHERE {
private:
    size_t findColumnIndex(const string& columnName, const Vector<string>& columnNames) const;
    const string* fieldValue(const string& columnName, const Vector<string>& columnNames,
                             const Vector<string>& fields);
    bool validateWhere(const WhereClause& filter, const Vector<string>& columnNames) const;
public:
    bool where(const Vector<string>& columnNames, const Vector<string>& fields,
               const WhereClause& filter);
};

class SELECT {
private:
    bool scan(size_t level, size_t offset, const Vector<string>& tables,
              const WhereClause& filter, const Vector<string>& columns,
              const Vector<string>& columnNames, Vector<string>& fields);
    void printIfMatches(const WhereClause& filter, const Vector<string>& columns,
                        const Vector<string>& columnNames, const Vector<string>& fields);
    bool copyRow(const Vector<string>& rowFields, size_t offset, size_t width,
                 Vector<string>& fields);
public:
    bool select(const Vector<string>& tables, const WhereClause& filter,
                const Vector<string>& columns);
};

class TableStorage {
public:
    bool findCSVforInsert(const string& tableName, const fs::path& pathToTable, fs::path& csvPath);
    bool appendCSVRow(const fs::path& csvPath, const int& newKey, const Vector<string>& values);
    void readSequence(const fs::path& sequencePath, int& newKey);
    void writeSequence(const fs::path& sequencePath, const int& newKey);
};