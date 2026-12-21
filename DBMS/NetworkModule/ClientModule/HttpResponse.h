#pragma once
#include <string>

using namespace std;

struct HttpResponse {
    int status = 0;
    string body;
    bool closeConnection = false;
};
