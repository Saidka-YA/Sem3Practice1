#include "SQL.h"
#include <stdexcept>
#include "SELECT.h"
#include "TableStorage.h"
#include "ColumnNames.h"
#include "../parsing/FileReader.h"

bool SQLcommands::insert(const string& tableName, const Vector<string>& values) {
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
    fs::path sequencePath = pathToTable / (tableName + "_pk_sequence");
    int newKey = storage.readSequence(sequencePath);

    fs::path csvPath;

    if (!storage.findCSVforInsert(tableName, pathToTable, csvPath)) {
        return false;
    }

    if (!storage.appendCSVRow(csvPath, newKey, values)) {
        return false;
    }
    
    storage.writeSequence(sequencePath, newKey);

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
    if (!rewriteCSV(pathToTable, filter, rowsDeleted, columnNames)) {
        return false;
    }

    if (!rowsDeleted) {
        output << "DELETE: no matching rows in table " << tableName << endl;
    }

    return true;
}

bool SQLcommands::rewriteCSV(const fs::path& pathToTable, const WhereClause& filter, bool& rowsDeleted, 
                             const Vector<string>& columnNames) {
    WHERE checker;
    FileReader tableReader(pathToTable);
    Vector<string> fields;
    int fileNumber = 1;

    while (true) {
        string fileName = to_string(fileNumber) + ".csv";
        fs::path csvPath = pathToTable / fileName;
        if (!fs::exists(csvPath)) {
            break;
        }

        ifstream tableFile(csvPath);
        string header;
        if (!getline(tableFile, header)) {
            throw runtime_error("ERROR: unable to read CSV header: " + csvPath.string());
        }

        fs::path tempPath = pathToTable / (fileName + ".tmp");
        ofstream tempFile(tempPath);
        if (!tempFile.is_open()) {
            throw runtime_error("ERROR: unable to open temporary CSV file: " + tempPath.string());
        }

        tempFile << header << endl;

        bool fileChanged = false;
        string line;
        while (getline(tableFile, line)) {
            tableReader.readLine(line, fields);

            if (fields.Size() != columnNames.Size()) {
                throw runtime_error("ERROR: wrong number of fields in CSV file: " + csvPath.string());
            }

            if (!checker.where(columnNames, fields, filter)) {
                tempFile << line << endl;
            } else {
                fileChanged = true;
            }
        }

        bool readError = tableFile.bad() || !tableFile.eof();
        tableFile.close();
        tempFile.close();

        if (readError || tempFile.fail()) {
            throw runtime_error("ERROR: unable to read CSV or write temporary file: " + csvPath.string());
        }

        try {
            if (fileChanged) {
                fs::rename(tempPath, csvPath);
                rowsDeleted = true;
            } else {
                fs::remove(tempPath);
            }
        } catch (const fs::filesystem_error& error) {
            throw runtime_error("ERROR: unable to finish DELETE for CSV file " 
                + csvPath.string() + ": " + error.code().message());
        }

        fileNumber++;
    }

    return true;

}
