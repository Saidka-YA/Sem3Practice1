#include "QueryService.h"
#include "../parsing/SQLparser.h"


string QueryService::execute(const string& command) {
    ostringstream result;

    MUTEX.lock();

    try {
        SQLParser parser(sql);
        if (!parser.execute(command, result)) {
            throw runtime_error("SQL query failed");
        }
    } catch (...) {
        MUTEX.unlock();
        throw;
    }

    MUTEX.unlock();
    return result.str();
}