#include "ExchangeRequestParser.h"
#include <cctype>
#include <sstream>
#include <utility>

string ExchangeRequestParser::trim(const string &text) const {
    size_t first = text.find_first_not_of(" \t");
    if (first == string::npos)
        return "";
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

string ExchangeRequestParser::lower(string text) const {
    for (char &ch : text)
        ch = tolower(static_cast<unsigned char>(ch));
    return text;
}

bool ExchangeRequestParser::validToken(const string &text) const {
    return !text.empty() && text.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789!#$%&'*+-.^_`|~") == string::npos;
}

bool ExchangeRequestParser::parseRequestLine(const string &line,
                                             HttpRequest &request) const {
    size_t first = line.find(' ');
    if (first == string::npos)
        return false;
    size_t second = line.find(' ', first + 1);
    if (second == string::npos || line.substr(second + 1) != "HTTP/1.1")
        return false;

    request.method = line.substr(0, first);
    request.path = line.substr(first + 1, second - first - 1);
    if (!validToken(request.method) || request.path.empty() || request.path[0] != '/')
        return false;
    for (unsigned char ch : request.path)
        if (ch <= ' ' || ch == 127)
            return false;
    return true;
}

bool ExchangeRequestParser::parseHeader(const string &line,
                                        HttpRequest &request) const {
    size_t colon = line.find(':');
    if (colon == string::npos || !validToken(line.substr(0, colon)))
        return false;
    for (unsigned char ch : line)
        if ((ch < ' ' && ch != '\t') || ch == 127)
            return false;

    string name = lower(line.substr(0, colon));
    string value = trim(line.substr(colon + 1));
    if (name == "transfer-encoding" || (name == "host" && value.empty()))
        return false;
    if (request.headers.count(name)) {
        if (name == "host" || name == "content-length" ||
            name == "content-type" || name == "x-user-key")
            return false;
        request.headers[name] += "," + value;
    } else {
        request.headers[name] = value;
    }
    return true;
}

int ExchangeRequestParser::readLength(const HttpRequest &request,
                                      size_t &length) const {
    bool needsBody = request.method == "POST" || request.method == "DELETE";
    if (!request.headers.count("content-length"))
        return needsBody ? 411 : 200;

    const string &value = request.headers.at("content-length");
    if (value.empty() || value.find_first_not_of("0123456789") != string::npos)
        return 400;
    for (char digit : value) {
        length = length * 10 + (digit - '0');
        if (length > 65536)
            return 413;
    }

    if (needsBody) {
        if (!request.headers.count("content-type"))
            return 415;
        string type = lower(request.headers.at("content-type"));
        if (type != "application/json" && type != "application/json; charset=utf-8" &&
            type != "application/json;charset=utf-8")
            return 415;
    }
    return 200;
}

int ExchangeRequestParser::parse(string &input, HttpRequest &request,
                                 bool &closeConnection) const {
    size_t end = input.find("\r\n\r\n");
    if (end == string::npos)
        return input.size() >= 8192 ? 431 : 0;
    size_t bodyStart = end + 4;
    if (bodyStart > 8192)
        return 431;

    HttpRequest parsed;
    size_t pos = input.find("\r\n");
    if (!parseRequestLine(input.substr(0, pos), parsed))
        return 400;
    while (pos < end) {
        size_t start = pos + 2;
        pos = input.find("\r\n", start);
        if (!parseHeader(input.substr(start, pos - start), parsed))
            return 400;
    }
    if (!parsed.headers.count("host"))
        return 400;

    size_t length = 0;
    int status = readLength(parsed, length);
    if (status != 200)
        return status;
    if (input.size() - bodyStart < length)
        return 0;

    closeConnection = false;
    if (parsed.headers.count("connection")) {
        istringstream options(parsed.headers.at("connection"));
        string option;
        while (getline(options, option, ','))
            if (lower(trim(option)) == "close")
                closeConnection = true;
    }

    parsed.body = input.substr(bodyStart, length);
    request = move(parsed);
    input.erase(0, bodyStart + length);
    return 200;
}
