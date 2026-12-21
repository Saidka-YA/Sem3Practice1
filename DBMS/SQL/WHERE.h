#pragma once
#include "../struct/Vector.hpp"
#include <string>

struct Condition {
    string columnName;
    string expectedValue;
    bool expectedIsColumn = false;
};

struct WhereClause {
    Vector<Vector<Condition>> groups;
};

class WHERE {
public:
    size_t findColumnIndex(const string& columnName, const Vector<string>& columnNames) const;
    const string* fieldValue(const string& columnName, const Vector<string>& columnNames,
                             const Vector<string>& fields);
    bool validateWhere(const WhereClause& filter, const Vector<string>& columnNames) const;
    bool where(const Vector<string>& columnNames, const Vector<string>& fields,
               const WhereClause& filter);
};
