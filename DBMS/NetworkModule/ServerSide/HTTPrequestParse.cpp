#include "HTTPrequestParse.h"
#include <cctype>
#include <sstream>

int HttpRequestParser::parse(string& input, string& sqlCommand, bool& closeConnection) const {
    const size_t end = input.find("\r\n\r\n");
    if (end == string::npos) {
        return input.size() >= 8192 ? 431 : 0;
    }

    const size_t bodyStart = end + 4;
    if (bodyStart > 8192) {
        return 431;
    }

    RequestHeaders headers;
    const int status = readHeaders(input.substr(0, end), headers);
    if (status != 200) {
        return status;
    }

    if (input.size() - bodyStart < static_cast<size_t>(headers.contentLength)) {
        return 0;
    }

    sqlCommand = input.substr(bodyStart, headers.contentLength);
    closeConnection = headers.closeConnection;
    input.erase(0, bodyStart + headers.contentLength);
    return 200;
}

int HttpRequestParser::parseRequestLine(const string& line) const {
    const size_t methodEnd = line.find(' ');
    if (methodEnd == string::npos || methodEnd == 0) {
        return 400;
    }

    const size_t pathEnd = line.find(' ', methodEnd + 1);
    if (pathEnd == string::npos || pathEnd == methodEnd + 1) {
        return 400;
    }

    const string method = line.substr(0, methodEnd);
    const string path = line.substr(methodEnd + 1, pathEnd - methodEnd - 1);
    const string version = line.substr(pathEnd + 1);

    if (version != "HTTP/1.1") {
        return 400;
    }
    if (path != "/query") {
        return 404;
    }
    if (method != "POST") {
        return 405;
    }
    return 200;
}

bool HttpRequestParser::validateHeader(const string& line, size_t colon) const {
    if (colon == string::npos || colon == 0) {
        return false;
    }

    const string name = line.substr(0, colon);
    if (name.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789!#$%&'*+-.^_`|~") != string::npos) {
        return false;
    }

    for (unsigned char ch : line) {
        if ((ch < ' ' && ch != '\t') || ch == 127) {
            return false;
        }
    }
    return true;
}

int HttpRequestParser::parseContentLength(const string& value, int& length) const {
    if (length != -1 || value.empty() ||
        value.find_first_not_of("0123456789") != string::npos) {
        return 400;
    }

    length = 0;
    for (char digit : value) {
        length = length * 10 + (digit - '0');
        if (length > 65536) {
            return 413;
        }
    }
    return 200;
}

bool HttpRequestParser::parseConnection(const string& value) const {
    istringstream options(value);
    string option;
    while (getline(options, option, ',')) {
        if (normalize(option) == "close") {
            return true;
        }
    }
    return false;
}

int HttpRequestParser::parseHeader(const string& line, RequestHeaders& headers) const {
    const size_t colon = line.find(':');
    if (!validateHeader(line, colon)) {
        return 400;
    }

    const string name = normalize(line.substr(0, colon));
    const string value = normalize(line.substr(colon + 1));

    if (name == "host") {
        if (headers.hasHost || value.empty()) {
            return 400;
        }
        headers.hasHost = true;
    } else if (name == "content-type") {
        if (headers.hasType) {
            return 400;
        }
        if (value != "text/plain" &&
            value != "text/plain; charset=utf-8" &&
            value != "text/plain;charset=utf-8") {
            return 400;
        }
        headers.hasType = true;
    } else if (name == "content-length") {
        return parseContentLength(value, headers.contentLength);
    } else if (name == "transfer-encoding") {
        return 400;
    } else if (name == "connection") {
        if (parseConnection(value)) {
            headers.closeConnection = true;
        }
    }
    return 200;
}

int HttpRequestParser::readHeaders(const string& text, RequestHeaders& headers) const {
    const size_t firstEnd = text.find("\r\n");
    const string firstLine = text.substr(0, firstEnd);
    int status = parseRequestLine(firstLine);
    if (status != 200) {
        return status;
    }

    size_t start = firstEnd == string::npos ? text.size() : firstEnd + 2;
    while (start < text.size()) {
        const size_t end = text.find("\r\n", start);
        const string line = text.substr(start, end - start);
        status = parseHeader(line, headers);
        if (status != 200) {
            return status;
        }
        start = end == string::npos ? text.size() : end + 2;
    }

    if (!headers.hasHost || !headers.hasType || headers.contentLength == -1) {
        return 400;
    }
    return 200;
}

string HttpRequestParser::normalize(string text) const {
    const size_t first = text.find_first_not_of(" \t");
    if (first == string::npos) {
        return {};
    }

    const size_t last = text.find_last_not_of(" \t");
    text = text.substr(first, last - first + 1);

    for (char& ch : text) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}
