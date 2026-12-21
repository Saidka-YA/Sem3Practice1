#pragma once
#include "../Configure/Configure.h"
#include "../struct/Vector.hpp"

inline void AppendColumnNames(ConfigureBD& config, const string& tableName, const string& prefix,
                       Vector<string>& columnNames) {
    columnNames.pushBack(prefix + tableName + "_id");
    for (size_t j = 0; j < config.countColumns(tableName); ++j) {
        columnNames.pushBack(prefix + config.columnName(tableName, j));
    }
}
