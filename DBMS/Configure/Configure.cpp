#include "Configure.h"


bool ConfigureBD::readJSON(const string& path){
    ifstream FileWithSchema(path);

    if (!FileWithSchema.is_open()){
        throw runtime_error("ERROR: unable to open schema file: " + path);
    }

    try {
        schema = json::parse(FileWithSchema);
    } catch (const json::parse_error&) {
        throw runtime_error("ERROR: invalid JSON in schema file: " + path);
    }
    FileWithSchema.close();

    if (!schema.is_object()) {
        throw runtime_error("ERROR: schema root must be an object");
    }
    if (!schema.contains("name") || !schema["name"].is_string()) {
        throw runtime_error ("ERROR: schema field 'name' must be a string");
    }
    if (!schema.contains("tuples_limit") || !schema["tuples_limit"].is_number_integer() 
        || schema["tuples_limit"] <= 0) {
        throw runtime_error("ERROR: schema field 'tuples_limit' must be a positive integer");
    }
    if (!schema.contains("structure") || !schema["structure"].is_object()) {
        throw runtime_error("ERROR: schema field 'structure' must be an object");
    }

    return true;
}

bool ConfigureBD::createCSVFile(const string& tableName, const fs::path& csvPath) {
    if (!fs::exists(csvPath)) {
        ofstream file(csvPath);
        if (!file.is_open()) {
            throw runtime_error("ERROR: unable to create CSV file: " + csvPath.string());
        }
        file << tableName << "_id,";
        bool first = true;
        for (size_t i = 0; i < countColumns(tableName); i++) {
            if (!first) {
                file << ',';
            }
            file << columnName(tableName, i);
            first = false;
        }
        file << '\n';
        file.close();
    }
    return true;  
}

bool ConfigureBD::createDirectories(const string& path) {
    
    if(!readJSON(path)) return false;

    const fs::path name = schema["name"].get<string>();

    for (const auto& table : schema["structure"].items()) {
        const string& tableName = table.key();
        fs::create_directories(name / tableName);
        if (!fs::exists( name / tableName / (tableName + "_id_sequence"))) {
            ofstream pk_sequence (name / tableName / (tableName + "_id_sequence"));
            if (!pk_sequence.is_open()) {
                throw runtime_error("ERROR: unable to create primary key sequence for table: " + tableName);
            }
            pk_sequence << 0;
            pk_sequence.close();
        }

        if (!fs::exists( name / tableName / (tableName + "_lock"))) {
            ofstream lockFile (name / tableName / (tableName + "_lock"));
            if (!lockFile.is_open()) {
                throw runtime_error("ERROR: unable to create lock file for table: " + tableName);
            }
            lockFile.close();   
        }

        if (!createCSVFile(tableName, name / tableName / "1.csv")) {
            throw runtime_error("ERROR: unable to create 1.csv for table: " + tableName);
        }
    }

    return true;
}

string ConfigureBD::databaseName() {
    return schema["name"].get<string>();
}

int ConfigureBD::tuplesLimit() {
    return schema["tuples_limit"].get<int>();
}

bool ConfigureBD::hasTable(const string& tableName) const {
    const auto& tables = schema.at("structure");
    return tables.contains(tableName) && tables.at(tableName).is_array();
}

size_t ConfigureBD::countColumns(const string& tableName) {
    return schema["structure"][tableName].size();
}

string ConfigureBD::columnName(const string& tableName, size_t index) const {
    return schema["structure"][tableName][index].get<string>();
}

TableLock::TableLock(const fs::path& lockPath) {
    fileDescriptor = open(lockPath.c_str(), O_RDWR);

    if (fileDescriptor == -1) {
        return;
    }

    if (flock(fileDescriptor, LOCK_EX | LOCK_NB) == -1) {
        close(fileDescriptor);
        fileDescriptor = -1;
    }
}

bool TableLock::isLocked() const {
    return fileDescriptor != -1;
}

TableLock::~TableLock() {
    if (fileDescriptor != -1) {
        close(fileDescriptor);
    }
}
