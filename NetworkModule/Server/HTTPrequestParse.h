#pragma once

#include <string>
using namespace std;

struct RequestHeaders {
    bool hasHost = false;
    bool hasType = false;
    bool closeConnection = false;
    int contentLength = -1;
};

class HttpRequestParser {
private:
    int readHeaders(const string& text, RequestHeaders& headers) const;
    int parseRequestLine(const string& line) const;
    int parseHeader(const string& line, RequestHeaders& headers) const;
    bool validateHeader(const string& line, size_t colon) const;
    int parseContentLength(const string& value, int& length) const;
    bool parseConnection(const string& value) const;
    string normalize(string text) const;

public:
    int parse(string& input, string& sqlCommand, bool& closeConnection) const;
};
