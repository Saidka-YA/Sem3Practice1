#include "HTTPrequestParse.h"

#include <cctype>
#include <sstream>

int HttpRequestParser::parse(string& input, string& sqlCommand, bool& closeConnection) {
    const size_t end = input.find("\r\n\r\n");
    if (end == string::npos) {
        return input.size() >= 8192 ? 431 : 0;
    }

    const size_t bodyStart = end + 4;
    if (bodyStart > 8192) {
        return 431;
    }

    int length = -1;
    bool close = false;
    const int status = readHeaders(input.substr(0, end), length, close);
    if (status != 200) {
        return status;
    }

    if (input.size() - bodyStart < static_cast<size_t>(length)) {
        return 0;
    }

    sqlCommand = input.substr(bodyStart, length);
    closeConnection = close;
    input.erase(0, bodyStart + length);
    return 200;
}

int HttpRequestParser::readHeaders(const string& text, int& length, bool& close) {
    const size_t firstEnd = text.find("\r\n");
    const string first = text.substr(0, firstEnd);
    const size_t methodEnd = first.find(' ');
    if (methodEnd == string::npos || methodEnd == 0) {
        return 400;
    }

    const size_t pathEnd = first.find(' ', methodEnd + 1);
    if (pathEnd == string::npos || pathEnd == methodEnd + 1 ||
        first.substr(pathEnd + 1) != "HTTP/1.1") {
        return 400;
    }

    if (first.substr(methodEnd + 1, pathEnd - methodEnd - 1) != "/query") {
        return 404;
    }
    if (first.substr(0, methodEnd) != "POST") {
        return 405;
    }

    bool hasHost = false;
    bool hasType = false;
    size_t start = firstEnd == string::npos ? text.size() : firstEnd + 2;

    while (start < text.size()) {
        const size_t end = text.find("\r\n", start);
        const string line = text.substr(start, end - start);
        start = end == string::npos ? text.size() : end + 2;

        const size_t colon = line.find(':');
        if (colon == string::npos || colon == 0 ||
            line.substr(0, colon).find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                "0123456789!#$%&'*+-.^_`|~") != string::npos) {
            return 400;
        }

        for (unsigned char ch : line) {
            if ((ch < ' ' && ch != '\t') || ch == 127) {
                return 400;
            }
        }

        const string name = normalize(line.substr(0, colon));
        const string value = normalize(line.substr(colon + 1));

        if (name == "host") {
            if (hasHost || value.empty()) {
                return 400;
            }
            hasHost = true;
        } else if (name == "content-type") {
            if (hasType || (value != "text/plain" && value != "text/plain; charset=utf-8" && value != "text/plain;charset=utf-8")) {
                return 400;
            }
            hasType = true;
        } else if (name == "content-length") {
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
        } else if (name == "transfer-encoding") {
            return 400;
        } else if (name == "connection") {
            istringstream options(value);
            string option;
            while (getline(options, option, ',')) {
                if (normalize(option) == "close") {
                    close = true;
                }
            }
        }
    }

    return hasHost && hasType && length != -1 ? 200 : 400;
}

string HttpRequestParser::normalize(string text) {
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
