#include "TableStorage.h"
#include <limits>
#include <stdexcept>

int TableStorage::readSequence(const fs::path& sequencePath) {
    ifstream sequence(sequencePath);
    int key;
    if (!sequence.is_open()) {
        throw runtime_error("Unable to open primary key sequence: " + sequencePath.string());
    }
    if (!(sequence >> key) || key < 0) {
        throw runtime_error("Invalid primary key sequence: " + sequencePath.string());
    }
    sequence.close();

    return key + 1;
}

void TableStorage::writeSequence(const fs::path& sequencePath, const int& newKey) {
    ofstream sequence(sequencePath);
    if (!sequence.is_open()) {
        throw runtime_error("Unable to open primary key sequence for writing: " + sequencePath.string());
    }
    sequence << newKey;
    sequence.close();
    if (sequence.fail()) {
        throw runtime_error("Unable to write primary key sequence: " + sequencePath.string());
    }
}

bool TableStorage::appendCSVRow(const fs::path& csvPath, const int& newKey, const Vector<string>& values) {
    
    ofstream tableFile(csvPath, ios::app);
    if (!tableFile.is_open()) {
        throw runtime_error("ERROR: unable to open CSV file for INSERT: " + csvPath.string());
    }
    tableFile << to_string(newKey);
    for (size_t i = 0; i < values.Size(); i++) {
        tableFile << ',';
        bool quote = values[i].find_first_of(",\"") != string::npos;
        if (quote) tableFile << '"';
        for (char ch : values[i]) {
            if (ch == '"') tableFile << '"';
            tableFile << ch;
        }
        if (quote) tableFile << '"';
    }
    tableFile << '\n';

    tableFile.flush();
    if (!tableFile) {
        throw runtime_error("ERROR: unable to write new row to CSV file: " + csvPath.string());
    }
    
    tableFile.close();
    if (tableFile.fail()) {
        throw runtime_error("ERROR: unable to close CSV file after INSERT: " + csvPath.string());
    }

    return true;
}

bool TableStorage::findCSVforInsert(const string& tableName, const fs::path& pathToTable, fs::path& csvPath) {
    int fileNumber = 1;
    while (true) {
        csvPath = pathToTable / fs::path(to_string(fileNumber) + ".csv");
        if (!fs::exists(csvPath)) {
            if (!config.createCSVFile(tableName, csvPath)) return false;
            break;
        }
        ifstream tableFile(csvPath);

        if (!tableFile.is_open()) {
            throw runtime_error("ERROR: unable to open CSV file: " + csvPath.string());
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
