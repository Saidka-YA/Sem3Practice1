#include "ClientSession.h"
#include "HTTPrequestParse.h"
#include <cstddef>
#include <exception>
#include <openssl/ssl.h>
#include <string>


int ClientSession::parseRequest(string& command, bool& closeConnection) {
    HttpRequestParser parser;
    char localBuffer[1024];
    while (true) {
        const int status = parser.parse(inputValue, command, closeConnection);
        if (status != 0) {
            return status;
        }

        ERR_clear_error();
        const int bytesRead = SSL_read(tlsConnection, localBuffer, sizeof(localBuffer));

        if (bytesRead <= 0) {
            const int tlsError = SSL_get_error(tlsConnection, bytesRead);

            if (tlsError == SSL_ERROR_ZERO_RETURN) {
                if (inputValue.empty()) {
                    return 0;
                }

                return 400;
            }

            throw std::runtime_error("SSL_read failed, TLS error");
        }

        inputValue.append(localBuffer, static_cast<size_t>(bytesRead));
    }
}

void ClientSession::runClientSession() {
    startTLS();
    while (true) {
        string input;
        bool closeConnection = false;
        int status = parseRequest(input, closeConnection);

        if (status == 0) {
            return;
        }

        if (status != 200) {
            sendAnswer(status, "Invalid HTTP request\n", true);
            return;
        }

        string text;
        try {
            text = queries.execute(input);
        } catch (const exception& error) {
            const string message = error.what();

            if (message == "ERROR: unknown command; expected SELECT, INSERT, or DELETE" ||
                message == "ERROR: string literal is missing a closing single quote" ||
                message.find("ERROR: SELECT column not found: ") == 0) {
                status = 400;
                text = message + "\n";
            } else {
                cerr << "Query error: " << message << endl;
                status = 500;
                text = "Internal server error\n";
            }
        }

        sendAnswer(status, text, closeConnection);

        if (closeConnection) {
            return;
        }
    }
}

void ClientSession::sendAnswer(int& status, const string& text, bool closeConnection) {
    string answer = "HTTP/1.1 " + to_string(status) + " \r\n";
    answer += "Content-Type: text/plain\r\n";
    answer += "Content-Length: " + to_string(text.size()) + "\r\n";

    if (status == 405) {
        answer += "Allow: POST\r\n";
    }

    if (closeConnection) {
        answer += "Connection: close\r\n";
    }

    answer += "\r\n" + text;

    size_t sent = 0;
    while (sent < answer.size()) {
        size_t sended = 0;

        const int result = SSL_write_ex(tlsConnection, answer.data() + sent, answer.size() - sent, &sended);

        if (result != 1) {
            throw std::runtime_error("SSL_write_ex failed, TLS error");
        }

        sent += sended;
    }
}

void ClientSession::startTLS() {
    tlsConnection = SSL_new(tlsContext);
    if (tlsConnection == nullptr) {
        throw std::runtime_error("SSL_new failed");
    }

    if (SSL_set_fd(tlsConnection, clientFD) != 1) {
        throw std::runtime_error("SSL_set_fd failed");
    }

    const int result = SSL_accept(tlsConnection);
    if (result != 1) {
        throw std::runtime_error("SSL_accept failed, TLS error");
    }
}

void ClientSession::shutdownTLS() {
    ERR_clear_error();
    const int result = SSL_shutdown(tlsConnection);

    if (result < 0) {
        throw std::runtime_error("SSL_shutdown failed, TLS error");
    }
}