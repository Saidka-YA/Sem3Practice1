#pragma once
#include <cstddef>
#include <string>
using namespace std;

struct ResponseHeaders {
    int status = 0;
    size_t contentLength = 0;
    bool closeConnection = false;
};

class HttpResponseParser {
private:
    int parseStatusLine(const string& line) const;
    size_t parseContentLength(const string& value) const;
    bool parseConnection(const string& value) const;
    string trim(const string& text) const;
    string toLower(string text) const;

public:
    ResponseHeaders parseHeaders(const string& headers) const;
};
