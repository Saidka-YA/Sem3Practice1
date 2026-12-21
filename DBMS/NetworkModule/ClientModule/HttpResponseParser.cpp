#include "HttpResponseParser.h"
#include <cctype>
#include <cstdint>
#include <sstream>
#include <stdexcept>

string HttpResponseParser::trim(const string& text) const {
    const size_t first = text.find_first_not_of(" \t\r");
    if (first == string::npos) {
        return "";
    }

    const size_t last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

string HttpResponseParser::toLower(string text) const {
    for (char& ch : text) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

int HttpResponseParser::parseStatusLine(const string& line) const {
    istringstream stream(line);
    string version;
    string code;
    if (!(stream >> version >> code)) {
        throw runtime_error("Некорректная строка статуса HTTP");
    }
    if (version != "HTTP/1.1") {
        throw runtime_error("Неподдерживаемая версия HTTP");
    }
    if (code.size() != 3 || code.find_first_not_of("0123456789") != string::npos) {
        throw runtime_error("Некорректный код ответа HTTP");
    }

    return stoi(code);
}

size_t HttpResponseParser::parseContentLength(const string& value) const {
    if (value.empty()) {
        throw runtime_error("Пустой Content-Length");
    }

    size_t length = 0;
    for (char ch : value) {
        if (ch < '0' || ch > '9') {
            throw runtime_error("Некорректный Content-Length");
        }

        const size_t digit = ch - '0';
        if (length > (SIZE_MAX - digit) / 10) {
            throw runtime_error("Слишком большой Content-Length");
        }
        length = length * 10 + digit;
    }

    return length;
}

bool HttpResponseParser::parseConnection(const string& value) const {
    istringstream options(toLower(value));
    string option;
    while (getline(options, option, ',')) {
        if (trim(option) == "close") {
            return true;
        }
    }
    return false;
}

ResponseHeaders HttpResponseParser::parseHeaders(const string& headers) const {
    istringstream stream(headers);
    string line;
    ResponseHeaders result;
    bool hasLength = false;

    if (!getline(stream, line)) {
        throw runtime_error("Отсутствует строка статуса HTTP");
    }
    result.status = parseStatusLine(line);

    while (getline(stream, line)) {
        const size_t colon = line.find(':');
        if (colon == string::npos || colon == 0) {
            throw runtime_error("Некорректный заголовок HTTP");
        }

        const string name = toLower(line.substr(0, colon));
        const string value = trim(line.substr(colon + 1));

        if (name == "content-length") {
            if (hasLength) {
                throw runtime_error("Повторный Content-Length");
            }
            result.contentLength = parseContentLength(value);
            hasLength = true;
        } else if (name == "connection") {
            if (parseConnection(value)) {
                result.closeConnection = true;
            }
        } else if (name == "transfer-encoding") {
            throw runtime_error("Transfer-Encoding не поддерживается");
        }
    }

    if (!hasLength) {
        throw runtime_error("Отсутствует Content-Length");
    }
    return result;
}
