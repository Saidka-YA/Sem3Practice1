#include "HttpClient.h"
#include "HttpResponseParser.h"
#include <sstream>
#include <stdexcept>

HttpClient::HttpClient(TLSConnection& connection, const string& host, const string& port)
    : connection(connection), hostHeader(host + ":" + port) {}

HttpResponse HttpClient::execute(const string& sqlCommand) {
    connection.writeAll(makeRequest(sqlCommand));
    return readResponse();
}

string HttpClient::makeRequest(const string& sqlCommand) const {
    ostringstream request;
    request << "POST /query HTTP/1.1\r\n"
            << "Host: " << hostHeader << "\r\n"
            << "Content-Type: text/plain\r\n"
            << "Content-Length: " << sqlCommand.size() << "\r\n"
            << "\r\n"
            << sqlCommand;

    return request.str();
}

void HttpClient::readMore() {
    char localBuffer[4096];
    const size_t bytesRead = connection.read(localBuffer, sizeof(localBuffer));

    if (bytesRead == 0) {
        throw runtime_error("Сервер закрыл соединение до конца ответа");
    }

    input.append(localBuffer, bytesRead);
}

size_t HttpClient::readHeaders() {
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

    return headerEnd;
}

HttpResponse HttpClient::readResponse() {
    const size_t headerEnd = readHeaders();
    const size_t bodyStart = headerEnd + 4;
    HttpResponseParser parser;
    const ResponseHeaders headers = parser.parseHeaders(input.substr(0, headerEnd));

    while (input.size() - bodyStart < headers.contentLength) {
        readMore();
    }

    HttpResponse response;
    response.status = headers.status;
    response.closeConnection = headers.closeConnection;
    response.body = input.substr(bodyStart, headers.contentLength);
    input.erase(0, bodyStart + headers.contentLength);

    return response;
}
