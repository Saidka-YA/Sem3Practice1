#pragma once
#include <string>
#include "TLSConnection.h"
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <cstdint>
using namespace std;

class HttpClient {
private:
    TLSConnection& connection;
    string hostHeader;
    string input;
    string makeRequest(const string& sqlCommand) const;
    int readResponse(string& body, bool& closeConnection);
    void readMore();

public:
    HttpClient(TLSConnection& connection, const string& host, const string& port);
    int execute(const string& sqlCommand, string& body, bool& closeConnection);

};