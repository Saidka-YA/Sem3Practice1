#include "WHERE.h"
#include <stdexcept>
#include <iostream>

size_t WHERE::findColumnIndex(const string& columnName, const Vector<string>& columnNames) const {
    for (size_t index = 0; index < columnNames.Size(); ++index) {
        if (columnNames[index] == columnName) {return index;}
    }  
    return columnNames.Size();
}

const string* WHERE::fieldValue(const string& columnName, const Vector<string>& columnNames,
                                      const Vector<string>& fields) {
    size_t index = findColumnIndex(columnName, columnNames);
    if (index == columnNames.Size()) {return nullptr;}
    return &fields[index];
}

bool WHERE::validateWhere(const WhereClause& filter, const Vector<string>& columnNames) const {
    size_t columnsCount = columnNames.Size();
    for (size_t i = 0; i < filter.groups.Size(); ++i) {
        const Vector<Condition>& group = filter.groups[i];
        for (size_t j = 0; j < group.Size(); j++) {
            const Condition& condition = group[j];
            if (findColumnIndex(condition.columnName, columnNames) == columnsCount) {
                throw runtime_error("ERROR: WHERE column not found: " + condition.columnName);
            }

            if (condition.expectedIsColumn &&
                findColumnIndex(condition.expectedValue, columnNames) == columnsCount) {
                throw runtime_error("ERROR: WHERE column not found: " + condition.expectedValue);
            }
        }
    }    
    return true;
}

bool WHERE::where(const Vector<string>& columnNames, const Vector<string>& fields, const WhereClause& filter) {
    for (size_t groupIndex = 0; groupIndex < filter.groups.Size(); ++groupIndex) {
        const Vector<Condition>& group = filter.groups[groupIndex];
        if (group.Size() == 0) {
            continue;
        }

        size_t conditionIndex = 0;
        for (; conditionIndex < group.Size(); ++conditionIndex) {
            const Condition& condition = group[conditionIndex];
            const string* leftValue = fieldValue(condition.columnName, columnNames, fields);

            const string* rightValue = &condition.expectedValue;
            if (condition.expectedIsColumn) {
                rightValue = fieldValue(condition.expectedValue, columnNames, fields);
            }

            if (leftValue == nullptr || rightValue == nullptr || *leftValue != *rightValue) {
                break;
            }
        }

        if (conditionIndex == group.Size()) {
            return true;
        }
    }

    return false;
}
