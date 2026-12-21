#pragma once
#include "WHERE.h"
#include <ostream>
#include <string>
#include "../Configure/Configure.h"
using namespace std;

class SQLcommands {
private:
    ConfigureBD& config;
    bool rewriteCSV(const fs::path& pathToTable, const WhereClause& filter, bool& rowsChanged,const Vector<string>& columnNames,
                    bool isUpdate, const Vector<string>& columns = {}, const Vector<string>& values = {});

public:
    SQLcommands(ConfigureBD& config) : config(config) {}
    bool insert(const string& tableName, const Vector<string>& values, ostream& output);
    bool select(const Vector<string>& tables, const WhereClause& filter,
                const Vector<string>& columns, ostream& output);
    bool DELETE(const string& tableName, const WhereClause& filter, ostream& output);
    bool update(const string& tableName, const Vector<string>& columns, const Vector<string>& values,
                const WhereClause& where, ostream& output);
};
