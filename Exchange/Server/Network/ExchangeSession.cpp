#include "ExchangeSession.h"
#include "ExchangeRequestParser.h"
#include <openssl/err.h>
#include <sstream>
#include <stdexcept>

void ExchangeSession::startTLS() {
    tlsConnection = SSL_new(tlsContext);
    if (tlsConnection == nullptr)
        throw runtime_error("SSL_new failed");

    if (SSL_set_fd(tlsConnection, clientFD) != 1)
        throw runtime_error("SSL_set_fd failed");

    if (SSL_accept(tlsConnection) != 1)
        throw runtime_error("SSL_accept failed, TLS error");
}

int ExchangeSession::parseRequest(HttpRequest &request, bool &closeConnection) {
    ExchangeRequestParser parser;
    char localBuffer[1024];

    while (true) {
        int status = parser.parse(inputValue, request, closeConnection);
        if (status != 0)
            return status;

        ERR_clear_error();
        int bytesRead = SSL_read(tlsConnection, localBuffer, sizeof(localBuffer));
        if (bytesRead <= 0) {
            int tlsError = SSL_get_error(tlsConnection, bytesRead);
            if (tlsError == SSL_ERROR_ZERO_RETURN)
                return inputValue.empty() ? 0 : 400;
            throw runtime_error("SSL_read failed, TLS error");
        }
        inputValue.append(localBuffer, bytesRead);
    }
}

string ExchangeSession::makeAnswer(const HttpResponse &response,
                                   const string &path) const {
    ostringstream answer;
    answer << "HTTP/1.1 " << response.status << " \r\n"
           << "Content-Type: application/json\r\n"
           << "Content-Length: " << response.body.size() << "\r\n";

    if (response.status == 405) {
        if (path == "/order")
            answer << "Allow: GET, POST, DELETE\r\n";
        else if (path == "/user")
            answer << "Allow: GET, POST\r\n";
        else
            answer << "Allow: GET\r\n";
    }

    if (response.closeConnection)
        answer << "Connection: close\r\n";

    answer << "\r\n" << response.body;
    return answer.str();
}

void ExchangeSession::sendAnswer(const string &answer) {
    size_t sent = 0;
    while (sent < answer.size()) {
        size_t bytesSent = 0;
        ERR_clear_error();
        int result = SSL_write_ex(tlsConnection, answer.data() + sent,
                                  answer.size() - sent, &bytesSent);
        if (result != 1)
            throw runtime_error("SSL_write_ex failed, TLS error");
        sent += bytesSent;
    }
}

void ExchangeSession::runClientSession() {
    startTLS();

    while (true) {
        HttpRequest request;
        bool closeConnection = false;
        int status = parseRequest(request, closeConnection);
        if (status == 0)
            return;

        if (status != 200) {
            HttpResponse response;
            response.status = status;
            response.body = "{\"error\":\"Invalid HTTP request\"}";
            response.closeConnection = true;
            sendAnswer(makeAnswer(response, request.path));
            return;
        }

        HttpResponse response = handler.handle(request);
        response.closeConnection = response.closeConnection || closeConnection;
        sendAnswer(makeAnswer(response, request.path));

        if (response.closeConnection)
            return;
    }
}

void ExchangeSession::shutdownTLS() {
    ERR_clear_error();
    if (SSL_shutdown(tlsConnection) < 0)
        throw runtime_error("SSL_shutdown failed, TLS error");
}
