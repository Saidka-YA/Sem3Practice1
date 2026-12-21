#pragma once
#include "../Configure/Configure.h"
#include "../struct/Vector.hpp"

class TableStorage {
private:
    ConfigureBD& config;
public:
    explicit TableStorage(ConfigureBD& config) : config(config) {}
    bool findCSVforInsert(const string& tableName, const fs::path& pathToTable, fs::path& csvPath);
    bool appendCSVRow(const fs::path& csvPath, const int& newKey, const Vector<string>& values);
    int readSequence(const fs::path& sequencePath);
    void writeSequence(const fs::path& sequencePath, const int& newKey);
};
