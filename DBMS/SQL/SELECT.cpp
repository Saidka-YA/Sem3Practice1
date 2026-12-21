#include "SELECT.h"
#include "../parsing/CSVWriter.h"
#include <stdexcept>
#include "ColumnNames.h"
#include "../parsing/FileReader.h"

bool SELECT::select() {
    if (tables.Size() == 0 || columns.Size() == 0) {
        throw runtime_error("ERROR: SELECT requires tables and columns");
    }

    for (size_t i = 0; i < tables.Size(); ++i) {
        fs::path path = fs::path(config.databaseName()) / tables[i];
        if (!fs::is_regular_file(path / "1.csv")) {
            throw runtime_error("ERROR: SELECT table not found or 1.csv missing: " + tables[i]);
        }
        AppendColumnNames(config, tables[i], tables[i] + ".", columnNames);
    }

    for (size_t i = 0; i < columns.Size(); ++i) {
        if (checker.findColumnIndex(columns[i], columnNames) == columnNames.Size()) {
            throw runtime_error("ERROR: SELECT column not found: " + columns[i]);
        }
    }

    if (!checker.validateWhere(filter, columnNames)) {
        return false;
    }

    for (size_t i = 0; i < columnNames.Size(); ++i) {
        fields.pushBack("");
    }

    return scan(0, 0);
}

bool SELECT::copyRow(const Vector<string>& rowFields, size_t offset, size_t width) {
    if (rowFields.Size() != width) {
        return false;
    }

    for (size_t i = 0; i < width; ++i) {
        fields[offset + i] = rowFields[i];
    }
    return true;
}

void SELECT::printIfMatches() {
    if (filter.groups.Size() != 0 && !checker.where(columnNames, fields, filter)) {
        return;
    }

    for (size_t index = 0; index < columns.Size(); ++index) {
        if (index > 0) {
            output << ',';
        }
        WriteCSVField(output, *checker.fieldValue(columns[index], columnNames, fields));
    }
    output << '\n';
}

bool SELECT::scan(size_t level, size_t offset) {
    if (level == tables.Size()) {
        printIfMatches();
        return true;
    }

    const string& tableName = tables[level];
    FileReader reader(fs::path(config.databaseName()) / tableName);
    size_t width = config.countColumns(tableName) + 1;
    string line;
    Vector<string> rowFields;

    while (reader.nextRow(line)) {
        reader.readLine(line, rowFields);
        if (!copyRow(rowFields, offset, width)) {
            throw runtime_error("ERROR: wrong number of fields in table: " + tableName);
        }

        if (!scan(level + 1, offset + width)) {
            return false;
        }
    }

    return true;
}
