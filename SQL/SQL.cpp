#include "SQL.h"
#include "../parsing/FileReader.h"

using namespace std;

bool SQLcommands::insert(const string& tableName, const Vector<string>& values) {
    if (values.Size() != config.countColumns(tableName)) {
        cerr << "ERROR: INSERT into " << tableName << " expects " << config.countColumns(tableName)
             << " values, got " << values.Size() << endl;
        return false;
    }

    fs::path pathToTable = fs::path(config.databaseName()) / tableName;

    TableLock tableLock(pathToTable / (tableName + "_lock"));
    if (!tableLock.isLocked()) {
        cerr << "ERROR: INSERT cannot lock table: " << tableName << endl;
        return false;
    }

    fs::path sequencePath = pathToTable / (tableName + "_pk_sequence");
    ifstream readPKSequence(sequencePath);
    if (!readPKSequence.is_open()) {
        cerr << "ERROR: unable to open primary key sequence: " << sequencePath << endl;
        return false;
    }
    int key; 
    if (!(readPKSequence >> key)) {
        cerr << "ERROR: invalid primary key sequence: " << sequencePath << endl;
        return false;
    }
    readPKSequence.close();
    int newKey = key + 1;

    fs::path csvPath;

    if (!findCSVforInsert(tableName, pathToTable, csvPath)) {
        return false;
    }

    if (!appendCSVRow(csvPath, newKey, values)) {
        return false;
    }
    
    ofstream writePKSequence(pathToTable / (tableName + "_pk_sequence"));
    if (!writePKSequence.is_open()) {
        cerr << "ERROR: unable to open primary key sequence for writing: " << sequencePath << endl;
        return false;
    }

    writePKSequence << newKey;

    writePKSequence.flush();
    if (!writePKSequence) {
        cerr << "ERROR: unable to write primary key sequence: " << sequencePath << endl;
        return false;
    }

    writePKSequence.close();

    if (writePKSequence.fail()) {
        cerr << "ERROR: unable to close primary key sequence: " << sequencePath << endl;
        return false;
    }

    return true;
}

bool SQLcommands::appendCSVRow(const fs::path& csvPath, const int& newKey, const Vector<string>& values) {
    
    ofstream tableFile(csvPath, ios::app);
    if (!tableFile.is_open()) {
        cerr << "ERROR: unable to open CSV file for INSERT: " << csvPath << endl;
        return false;
    }
    tableFile << to_string(newKey) << ',';
    bool first = true;
    for (size_t i = 0; i < values.Size(); i++) {
        if (!first) {
            tableFile << ',';
        }
        bool quote = values[i].find_first_of(",\"") != string::npos;
        if (quote) tableFile << '"';
        for (char ch : values[i]) {
            if (ch == '"') tableFile << '"';
            tableFile << ch;
        }
        if (quote) tableFile << '"';
        first = false;
    }
    tableFile << '\n';

    tableFile.flush();
    if (!tableFile) {
        cerr << "ERROR: unable to write new row to CSV file: " << csvPath << endl;
        return false;
    }
    
    tableFile.close();
    if (tableFile.fail()) {
        cerr << "ERROR: unable to close CSV file after INSERT: " << csvPath << endl;
        return false;
    }

    return true;
}

bool SQLcommands::findCSVforInsert(const string& tableName, const fs::path& pathToTable, fs::path& csvPath) {
    int fileNumber = 1;
    while (true) {
        csvPath = pathToTable / fs::path(to_string(fileNumber) + ".csv");
        if (!fs::exists(csvPath)) {
            if (!config.createCSVFile(tableName, csvPath)) return false;
            break;
        }
        ifstream tableFile(csvPath);

        if (!tableFile.is_open()) {
            cerr << "ERROR: unable to open CSV file: " << csvPath << endl;
            return false;
        }

        string line, header; getline(tableFile, header);
        int count = 0;
        while (getline(tableFile, line)) {
            count++;
        }
        if (count < config.tuplesLimit()) {
            break;
        } 
        fileNumber++;
    }

    return true;
}

const string* SQLcommands::fieldValue(const string& columnName, const Vector<string>& columnNames,
                                      const Vector<string>& fields) {
    for (size_t index = 0; index < columnNames.Size(); ++index) {
        if (columnNames[index] == columnName) {
            return &fields[index];
        }
    }

    return nullptr;
}

bool SQLcommands::where(const Vector<string>& columnNames, const Vector<string>& fields, const WhereClause& filter) {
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

bool SQLcommands::select(const Vector<string>& tables, const WhereClause& filter,
                         const Vector<string>& columns) {
    if (tables.Size() == 0 || columns.Size() == 0) {
        return false;
    }

    Vector<string> columnNames;
    Vector<string> fields;

    for (size_t i = 0; i < tables.Size(); ++i) {
        fs::path path = fs::path(config.databaseName()) / tables[i];
        if (!fs::is_regular_file(path / "1.csv")) {
            cerr << "ERROR: SELECT table not found or 1.csv missing: " << tables[i] << endl;
            return false;
        }

        columnNames.pushBack(tables[i] + "." + tables[i] + "_pk");
        fields.pushBack("");

        for (size_t j = 0; j < config.countColumns(tables[i]); ++j) {
            columnNames.pushBack(tables[i] + "." + config.columnName(tables[i], j));
            fields.pushBack("");
        }
    }

    for (size_t i = 0; i < columns.Size(); ++i) {
        if (fieldValue(columns[i], columnNames, fields) == nullptr) {
            cerr << "ERROR: SELECT column not found: " << columns[i] << endl;
            return false;
        }
    }

    for (size_t i = 0; i < filter.groups.Size(); ++i) {
        const Vector<Condition>& group = filter.groups[i];
        for (size_t j = 0; j < group.Size(); ++j) {
            const Condition& condition = group[j];

            if (fieldValue(condition.columnName, columnNames, fields) == nullptr) {
                cerr << "ERROR: WHERE column not found: " << condition.columnName << endl;
                return false;
            }

            if (condition.expectedIsColumn &&
                fieldValue(condition.expectedValue, columnNames, fields) == nullptr) {
                cerr << "ERROR: WHERE column not found: " << condition.expectedValue << endl;
                return false;
            }
        }
    }

    if (!scan(0, 0, tables, filter, columns, columnNames, fields)) {
        return false;
    }

    return true;
}

bool SQLcommands::copyRow(const Vector<string>& rowFields, size_t offset, size_t width,
                          Vector<string>& fields) {
    if (rowFields.Size() != width) {
        return false;
    }

    for (size_t i = 0; i < width; ++i) {
        fields[offset + i] = rowFields[i];
    }
    return true;
}

void SQLcommands::printIfMatches(const WhereClause& filter, const Vector<string>& columns,
                                 const Vector<string>& columnNames, const Vector<string>& fields) {
    if (filter.groups.Size() != 0 && !where(columnNames, fields, filter)) {
        return;
    }

    for (size_t index = 0; index < columns.Size(); ++index) {
        if (index > 0) {
            cout << ',';
        }
        cout << *fieldValue(columns[index], columnNames, fields);
    }
    cout << '\n';
}

bool SQLcommands::scan(size_t level, size_t offset, const Vector<string>& tables,
                       const WhereClause& filter, const Vector<string>& columns,
                       const Vector<string>& columnNames, Vector<string>& fields) {
    if (level == tables.Size()) {
        printIfMatches(filter, columns, columnNames, fields);
        return true;
    }

    const string& tableName = tables[level];
    FileReader reader(fs::path(config.databaseName()) / tableName);
    size_t width = config.countColumns(tableName) + 1;
    string line;
    Vector<string> rowFields;

    while (reader.nextRow(line)) {
        reader.readLine(line, rowFields);
        if (!copyRow(rowFields, offset, width, fields)) {
            cerr << "ERROR: wrong number of fields in table: " << tableName << endl;
            return false;
        }

        if (!scan(level + 1, offset + width, tables, filter, columns, columnNames, fields)) {
            return false;
        }
    }

    if (reader.hasReadError()) {
        cerr << "ERROR: unable to read CSV files for table: " << tableName << endl;
        return false;
    }
    return true;
}

bool SQLcommands::DELETE(const string& tableName, const WhereClause& filter) {
    fs::path pathToTable = fs::path(config.databaseName()) / tableName;
    if (!fs::is_directory(pathToTable)) {
        cerr << "ERROR: DELETE table not found: " << tableName << endl;
        return false;
    }

    if (filter.groups.Size() == 0) {
        return false;
    }

    for (size_t i = 0; i < filter.groups.Size(); ++i) {
        const Vector<Condition>& group = filter.groups[i];
        if (group.Size() == 0) {
            return false;
        }

        for (size_t j = 0; j < group.Size(); ++j) {
            const Condition& condition = group[j];
            for (size_t side = 0; side < (condition.expectedIsColumn ? 2 : 1); ++side) {
                const string& columnName = side == 0
                    ? condition.columnName
                    : condition.expectedValue;
                bool found = columnName == tableName + "_pk";

                for (size_t c = 0; !found && c < config.countColumns(tableName); c++) {
                    if (config.columnName(tableName, c) == columnName) {
                        found = true;
                    }
                }

                if (!found) {
                    cerr << "ERROR: DELETE column not found in table " << tableName 
                         << ": " << columnName << endl;
                    return false;
                }
            }
        }
    }

    TableLock tableLock(pathToTable / (tableName + "_lock"));
    if (!tableLock.isLocked()) {
        cerr << "ERROR: DELETE cannot lock table: " << tableName << '\n';
        return false;
    }

    bool rowsDeleted = false;
    if (!rewriteCSV(pathToTable, tableName, filter, rowsDeleted)) {
        return false;
    }

    if (!rowsDeleted) {
        cout << "DELETE: no matching rows in table " << tableName << '\n';
    }

    return true;
}

bool SQLcommands::rewriteCSV(const fs::path& pathToTable, const string& tableName,
                             const WhereClause& filter, bool& rowsDeleted) {
    Vector<string> columnNames;
    columnNames.pushBack(tableName + "_pk");
    size_t columnCount = config.countColumns(tableName);
    for (size_t i = 0; i < columnCount; ++i) {
        columnNames.pushBack(config.columnName(tableName, i));
    }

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
            cerr << "ERROR: unable to read CSV header: " << csvPath << endl;
            return false;
        }

        fs::path tempPath = pathToTable / (fileName + ".tmp");
        ofstream tempFile(tempPath);
        if (!tempFile.is_open()) {
            cerr << "ERROR: unable to open temporary CSV file: " << tempPath << endl;
            return false;
        }

        tempFile << header << endl;

        bool fileChanged = false;
        string line;
        while (getline(tableFile, line)) {
            tableReader.readLine(line, fields);

            if (fields.Size() != columnNames.Size()) {
                cerr << "ERROR: wrong number of fields in CSV file: " << csvPath << endl;
                return false;
            }

            if (!where(columnNames, fields, filter)) {
                tempFile << line << endl;
            } else {
                fileChanged = true;
            }
        }

        bool readError = tableFile.bad() || !tableFile.eof();
        tableFile.close();
        tempFile.close();

        if (readError || tempFile.fail()) {
            cerr << "ERROR: unable to read CSV or write temporary file: " << csvPath << endl;
            return false;
        }

        try {
            if (fileChanged) {
                fs::rename(tempPath, csvPath);
                rowsDeleted = true;
            } else {
                fs::remove(tempPath);
            }
        } catch (const fs::filesystem_error& error) {
            cerr << "ERROR: unable to finish DELETE for CSV file " << csvPath
                 << ": " << error.code().message() << endl;
            return false;
        }

        fileNumber++;
    }

    return true;

}
