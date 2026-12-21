#pragma once
#include <mutex>
#include "../SQL/SQL.h"

using namespace std;

class QueryService {
private:
    SQLcommands& sql;
    mutex MUTEX;
public:
    explicit QueryService(SQLcommands& sql) : sql(sql) {}
    string execute(const string& command);
};