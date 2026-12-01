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
    const string* fieldValue(const string& columnName, const Vector<string>& columnNames,
                             const Vector<string>& fields);
    bool copyRow(const Vector<string>& rowFields, size_t offset, size_t width,
                 Vector<string>& fields);
    void printIfMatches(const WhereClause& filter, const Vector<string>& columns,
                        const Vector<string>& columnNames, const Vector<string>& fields);
    bool scan(size_t level, size_t offset, const Vector<string>& tables,
              const WhereClause& filter, const Vector<string>& columns,
              const Vector<string>& columnNames, Vector<string>& fields);
    bool appendCSVRow(const fs::path& csvPath, const int& newKey, const Vector<string>& values);
    bool findCSVforInsert(const string& tableName, const fs::path& pathToTable, fs::path& csvPath);
    bool rewriteCSV(const fs::path& pathToTable,const WhereClause& filter,
                    bool& rowsDeleted, const Vector<string>& columnNames);
    size_t findColumnIndex(const string& columnName, const Vector<string>& columnNames) const;
    bool validateWhere(const WhereClause& filter, const Vector<string>& columnNames) const;
    void AppendColumnNames(const string& tableName, const string& prefix, Vector<string>& columnNames);
public:
    bool insert(const string& tableName, const Vector<string>& values);
    SQLcommands(ConfigureBD& config) : config(config) {}
    bool where(const Vector<string>& columnNames, const Vector<string>& fields,
               const WhereClause& filter);
    bool select(const Vector<string>& tables, const WhereClause& filter,
                const Vector<string>& columns);
    bool DELETE(const string& tableName, const WhereClause& filter);
};
