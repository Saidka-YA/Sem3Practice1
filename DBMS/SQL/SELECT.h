#pragma once
#include "WHERE.h"
#include <ostream>
#include "../Configure/Configure.h"

class SELECT {
private:
    ConfigureBD& config;
    const Vector<string>& tables;
    const WhereClause& filter;
    const Vector<string>& columns;
    std::ostream& output;
    Vector<string> columnNames;
    Vector<string> fields;
    WHERE checker;

    bool scan(size_t level, size_t offset);
    void printIfMatches();
    bool copyRow(const Vector<string>& rowFields, size_t offset, size_t width);
public:
    SELECT(ConfigureBD& config, const Vector<string>& tables, const WhereClause& filter,
           const Vector<string>& columns, ostream& output)
        : config(config), tables(tables), filter(filter), columns(columns), output(output) {}
    bool select();
};
