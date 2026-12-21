#pragma once
#include "TLSConnection.h"
#include "HttpResponse.h"
#include <string>
using namespace std;

class HttpClient {
private:
    TLSConnection& connection;
    string hostHeader;
    string input;

    string makeRequest(const string& sqlCommand) const;
    void readMore();
    size_t readHeaders();
    HttpResponse readResponse();

public:
    HttpClient(TLSConnection& connection, const string& host, const string& port);
    HttpResponse execute(const string& sqlCommand);
};
