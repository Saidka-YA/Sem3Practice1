#pragma once
#include "WHERE.h"
#include <ostream>
#include "../Configure/Configure.h"
using namespace std;

class SQLcommands {
private:
    ConfigureBD& config;
    bool rewriteCSV(const fs::path& pathToTable,const WhereClause& filter,
                    bool& rowsDeleted, const Vector<string>& columnNames);

public:
    SQLcommands(ConfigureBD& config) : config(config) {}
    bool insert(const string& tableName, const Vector<string>& values);
    bool select(const Vector<string>& tables, const WhereClause& filter,
                const Vector<string>& columns, ostream& output);
    bool DELETE(const string& tableName, const WhereClause& filter, ostream& output);
};
