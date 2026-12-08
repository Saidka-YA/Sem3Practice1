#include "HttpClient.h"

HttpClient::HttpClient(TLSConnection& connection, const string& host, const string& port)
    : connection(connection), hostHeader(host + ":" + port) {}

int HttpClient::execute(const string& sqlCommand, string& body, bool& closeConnection) {
    connection.writeAll(makeRequest(sqlCommand));
    return readResponse(body, closeConnection);
}

string HttpClient::makeRequest(const string& sqlCommand) const {
    string request = "POST /query HTTP/1.1\r\n";
    request += "Host: " + hostHeader + "\r\n";
    request += "Content-Type: text/plain\r\n";
    request += "Content-Length: " + to_string(sqlCommand.size()) + "\r\n";
    request += "\r\n";
    request += sqlCommand;

    return request;
}

void HttpClient::readMore() {
    char localBuffer[4096];
    const size_t alreadyGet = connection.read(localBuffer, sizeof(localBuffer));

    if (alreadyGet  == 0) {
        throw runtime_error("Сервер закрыл соединение до конца ответа");
    }

    input.append(localBuffer, alreadyGet);
}

int HttpClient::readResponse(string& body, bool& closeConnection) {
    const size_t maxHeaders = 8192;
    size_t headerEnd = input.find("\r\n\r\n");

    while (headerEnd == string::npos) {
        if (input.size() >= maxHeaders) {
            throw runtime_error("Слишком большие заголовки ответа");
        }

        readMore();
        headerEnd = input.find("\r\n\r\n");
    }

    const size_t bodyStart = headerEnd + 4;
    if (bodyStart > maxHeaders) {
        throw runtime_error("Слишком большие заголовки ответа");
    }

    istringstream headers(input.substr(0, headerEnd));
    string line;
    getline(headers, line);

    istringstream statusLine(line);
    string version;
    string code;
    if (!(statusLine >> version >> code) || version != "HTTP/1.1" ||
        code.size() != 3 || code.find_first_not_of("0123456789") != string::npos) {
        throw runtime_error("Некорректная строка статуса HTTP");
    }
    const int status = stoi(code);

    size_t length = 0;
    bool hasLength = false;
    closeConnection = false;

    while (getline(headers, line)) {
        const size_t colon = line.find(':');
        if (colon == string::npos || colon == 0) {
            throw runtime_error("Некорректный заголовок HTTP");
        }

        string name = line.substr(0, colon);
        string value = line.substr(colon + 1);

        for (char& ch : name) {
            ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
        }

        const size_t first = value.find_first_not_of(" \t\r");
        if (first == string::npos) {
            value.clear();
        } else {
            const size_t last = value.find_last_not_of(" \t\r");
            value = value.substr(first, last - first + 1);
        }

        if (name == "content-length") {
            if (hasLength || value.empty()) {
                throw runtime_error("Некорректный Content-Length");
            }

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

            hasLength = true;
        } else if (name == "transfer-encoding") {
            throw runtime_error("Сервер прислал неподдерживаемый Transfer-Encoding");
        } else if (name == "connection") {
            for (char& ch : value) {
                ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
            }

            istringstream options(value);
            string option;
            while (getline(options, option, ',')) {
                const size_t begin = option.find_first_not_of(" \t");
                const size_t end = option.find_last_not_of(" \t");
                if (begin != string::npos && option.substr(begin, end - begin + 1) == "close") {
                    closeConnection = true;
                }
            }
        }
    }

    if (!hasLength) {
        throw runtime_error("В HTTP-ответе отсутствует Content-Length");
    }

    while (input.size() - bodyStart < length) {
        readMore();
    }

    body = input.substr(bodyStart, length);
    input.erase(0, bodyStart + length);
    return status;
}