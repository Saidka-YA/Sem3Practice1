#include "Configure.h"


bool ConfigureBD::readJSON(const string& path){
    ifstream FileWithSchema(path);

    if (!FileWithSchema.is_open()){
        cerr << "ERROR: unable to open schema file: " << path << endl;
        return false;
    }

    try {
        schema = json::parse(FileWithSchema);
    } catch (const json::parse_error&) {
        cerr << "ERROR: invalid JSON in schema file: " << path << endl;
        return false;
    }
    FileWithSchema.close();

    if (!schema.is_object()) {
        cerr << "ERROR: schema root must be an object\n";
        return false;
    }
    if (!schema.contains("name") || !schema["name"].is_string()) {
        cerr << "ERROR: schema field 'name' must be a string\n";
        return false;
    }
    if (!schema.contains("tuples_limit") || !schema["tuples_limit"].is_number_integer() || schema["tuples_limit"] <= 0) {
        cerr << "ERROR: schema field 'tuples_limit' must be a positive integer\n";
        return false;
    }
    if (!schema.contains("structure") || !schema["structure"].is_object()) {
        cerr << "ERROR: schema field 'structure' must be an object\n";
        return false;
    }

    return true;
}

bool ConfigureBD::createCSVFile(const string& tableName, const fs::path& csvPath) {
    if (!fs::exists(csvPath)) {
        ofstream file(csvPath);
        if (!file.is_open()) {
            cerr << "ERROR: unable to create CSV file: " << csvPath << endl;
            return false;
        }
        file << tableName << "_pk,";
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
        if (!fs::exists( name / tableName / (tableName + "_pk_sequence"))) {
            ofstream pk_sequence (name / tableName / (tableName + "_pk_sequence"));
            if (!pk_sequence.is_open()) {
                cerr << "ERROR: unable to create primary key sequence for table: " << tableName << endl;
                return false;
            }
            pk_sequence << 0;
            pk_sequence.close();
        }

        if (!fs::exists( name / tableName / (tableName + "_lock"))) {
            ofstream lockFile (name / tableName / (tableName + "_lock"));
            if (!lockFile.is_open()) {
                cerr << "ERROR: unable to create lock file for table: " << tableName << endl;
                return false;
            }
            lockFile.close();   
        }

        if (!createCSVFile(tableName, name / tableName / "1.csv")) {
            cerr << "ERROR: unable to create 1.csv for table: " << tableName << endl;
            return false;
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
