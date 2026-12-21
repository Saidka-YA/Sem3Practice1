#include "SQL.h"
#include "../parsing/CSVWriter.h"
#include <stdexcept>
#include "SELECT.h"
#include "TableStorage.h"
#include "ColumnNames.h"
#include "../parsing/FileReader.h"

bool SQLcommands::insert(const string& tableName, const Vector<string>& values, ostream& output) {
    if (values.Size() != config.countColumns(tableName)) {
        throw runtime_error("ERROR: INSERT into " + tableName + 
            " expects " + to_string(config.countColumns(tableName)) + 
            " values, got " + to_string(values.Size()));
    }

    fs::path pathToTable = fs::path(config.databaseName()) / tableName;

    TableLock tableLock(pathToTable / (tableName + "_lock"));
    if (!tableLock.isLocked()) {
        throw runtime_error("ERROR: INSERT cannot lock table: " + tableName);
    }

    TableStorage storage(config);
    fs::path sequencePath = pathToTable / (tableName + "_id_sequence");
    int newKey = storage.readSequence(sequencePath);

    fs::path csvPath;

    if (!storage.findCSVforInsert(tableName, pathToTable, csvPath)) {
        return false;
    }

    if (!storage.appendCSVRow(csvPath, newKey, values)) {
        return false;
    }
    
    storage.writeSequence(sequencePath, newKey);
    output << newKey << '\n';

    return true;
}

bool SQLcommands::update(const string& tableName, const Vector<string>& columns, const Vector<string>& values,
            const WhereClause& where, ostream& output) {
    const fs::path pathToTable = fs::path(config.databaseName()) / tableName;
    if (!config.hasTable(tableName) || !fs::is_directory(pathToTable)) {
        throw runtime_error("ERROR: UPDATE table not found: " + tableName);
    }

    if (where.groups.Size() == 0) {
        throw runtime_error("ERROR: UPDATE requires a WHERE clause");
    }

    Vector<string> columnNames;
    WHERE checker;
    AppendColumnNames(config, tableName, "", columnNames);
    if (!checker.validateWhere(where, columnNames)) {
        return false;
    }
    TableLock tableLock(pathToTable / (tableName + "_lock"));
    if (!tableLock.isLocked()) {
        throw runtime_error("ERROR: cannot lock table for UPDATE: " + tableName);
    }

    bool rowsChanged = false;
    if (!rewriteCSV(pathToTable, where, rowsChanged, columnNames, true, columns, values)) {
        return false;
    }

    if (!rowsChanged) {
        output << "UPDATE: no matching rows in table " << tableName << endl;
    }

    return true;

}

bool SQLcommands::select(const Vector<string>& tables, const WhereClause& filter,
                         const Vector<string>& columns, ostream& output) {
    SELECT executor(config, tables, filter, columns, output);
    return executor.select();
}

bool SQLcommands::DELETE(const string& tableName, const WhereClause& filter, ostream& output) {
    fs::path pathToTable = fs::path(config.databaseName()) / tableName;
    if (!fs::is_directory(pathToTable)) {
        throw runtime_error("ERROR: DELETE table not found: " + tableName);
    }

    if (filter.groups.Size() == 0) {
        throw runtime_error("ERROR: DELETE requires a WHERE clause");
    }

    Vector<string> columnNames;
    WHERE checker;
    AppendColumnNames(config, tableName, "", columnNames);

    if (!checker.validateWhere(filter, columnNames)) {
        return false;
    }

    TableLock tableLock(pathToTable / (tableName + "_lock"));
    if (!tableLock.isLocked()) {
        throw runtime_error("ERROR: DELETE cannot lock table: " + tableName);
    }

    bool rowsDeleted = false;
    if (!rewriteCSV(pathToTable, filter, rowsDeleted, columnNames, false)) {
        return false;
    }

    if (!rowsDeleted) {
        output << "DELETE: no matching rows in table " << tableName << endl;
    }

    return true;
}

bool SQLcommands::rewriteCSV(const fs::path& pathToTable, const WhereClause& filter, bool& rowsChanged, const Vector<string>& columnNames,
                             bool isUpdate, const Vector<string>& columns, const Vector<string>& values) {
    WHERE checker;
    Vector<size_t> indexes;
    rowsChanged = false;

    if (isUpdate) {
        if (columns.Size() == 0 || columns.Size() != values.Size()) {
            throw runtime_error("ERROR: UPDATE invalid assignments");
        }

        for (size_t i = 0; i < columns.Size(); ++i) {
            const size_t index = checker.findColumnIndex(columns[i], columnNames);

            if (index == columnNames.Size()) {
                throw runtime_error("ERROR: UPDATE unknown SET column: " + columns[i]);
            }

            if (index == 0) {
                throw runtime_error("ERROR: UPDATE cannot change primary key");
            }

            if (values[i].find_first_of("\r\n") != string::npos) {
                throw runtime_error("ERROR: UPDATE newline in value");
            }

            indexes.pushBack(index);
        }
    }

    FileReader tableReader(pathToTable);
    Vector<string> fields;

    for (int fileNumber = 1; ; ++fileNumber) {
        const string fileName = to_string(fileNumber) + ".csv";
        const fs::path csvPath = pathToTable / fileName;

        if (!fs::exists(csvPath)) {
            break;
        }

        ifstream tableFile(csvPath);
        string line;

        if (!getline(tableFile, line)) {
            throw runtime_error("ERROR: cannot read header: " + csvPath.string());
        }

        const fs::path tempPath = pathToTable / (fileName + ".tmp");
        ofstream tempFile(tempPath);

        if (!tempFile) {
            throw runtime_error("ERROR: cannot open " + tempPath.string());
        }

        tempFile << line << '\n';

        bool fileChanged = false;

        while (getline(tableFile, line)) {
            tableReader.readLine(line, fields);

            if (fields.Size() != columnNames.Size()) {
                throw runtime_error("ERROR: invalid row: " + csvPath.string());
            }

            if (!checker.where(columnNames, fields, filter)) {
                tempFile << line << '\n';
                continue;
            }

            fileChanged = true;

            if (!isUpdate) {
                continue;
            }

            for (size_t i = 0; i < indexes.Size(); ++i) {
                fields[indexes[i]] = values[i];
            }

            for (size_t i = 0; i < fields.Size(); ++i) {
                if (i > 0) {
                    tempFile << ',';
                }

                WriteCSVField(tempFile, fields[i]);
            }

            tempFile << '\n';
        }

        const bool readError = tableFile.bad() || !tableFile.eof();

        tableFile.close();
        tempFile.close();

        if (readError || tempFile.fail()) {
            throw runtime_error("ERROR: cannot rewrite " + csvPath.string());
        }

        if (fileChanged) {
            fs::rename(tempPath, csvPath);
            rowsChanged = true;
        } else {
            fs::remove(tempPath);
        }
    }

    return true;
}
