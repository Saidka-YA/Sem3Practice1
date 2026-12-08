#pragma once

#include <string>
using namespace std;

class HttpRequestParser {
public:
    int parse(string& input, string& sql, bool& closeConnection);

private:
    int readHeaders(const string& text, int& length, bool& closeConnection);
    string normalize(string text);
};