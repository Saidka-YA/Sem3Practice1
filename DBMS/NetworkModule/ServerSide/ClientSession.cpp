#include "ClientSession.h"
#include "HTTPrequestParse.h"
#include <cstddef>
#include <exception>
#include <openssl/ssl.h>
#include <string>
#include <sstream>
#include <stdexcept>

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

            throw runtime_error("SSL_read failed, TLS error");
        }

        inputValue.append(localBuffer, static_cast<size_t>(bytesRead));
    }
}

void ClientSession::runClientSession() {
    startTLS();
    while (true) {
        string command;
        bool closeConnection = false;
        int status = parseRequest(command, closeConnection);

        if (status == 0) {
            return;
        }
        if (status != 200) {
            sendAnswer(makeAnswer(status, "Invalid HTTP request\n", true));
            return;
        }

        string text;
        status = executeQuery(command, text);
        const string answer = makeAnswer(status, text, closeConnection);
        sendAnswer(answer);

        if (closeConnection) {
            return;
        }
    }
}

int ClientSession::executeQuery(const string& command, string& text) {
    try {
        text = queries.execute(command);
        return 200;
    } catch (const exception& error) {
        const string message = error.what();

        if (message == "ERROR: unknown command; expected SELECT, INSERT, UPDATE, or DELETE" ||
            message == "ERROR: string literal is missing a closing single quote" ||
            message.find("ERROR: UPDATE ") == 0 ||
            message.find("ERROR: WHERE column not found: ") == 0 ||
            message.find("ERROR: SELECT column not found: ") == 0) {
            text = message + "\n";
            return 400;
        }

        cerr << "Query error: " << message << endl;
        text = "Internal server error\n";
        return 500;
    }
}

string ClientSession::makeAnswer(int status, const string& text, bool closeConnection) const {
    ostringstream answer;
    answer << "HTTP/1.1 " << status << " \r\n"
           << "Content-Type: text/plain\r\n"
           << "Content-Length: " << text.size() << "\r\n";

    if (status == 405) {
        answer << "Allow: POST\r\n";
    }
    if (closeConnection) {
        answer << "Connection: close\r\n";
    }

    answer << "\r\n" << text;
    return answer.str();
}

void ClientSession::sendAnswer(const string& answer) {
    size_t sent = 0;
    while (sent < answer.size()) {
        size_t bytesSent = 0;
        ERR_clear_error();
        const int result = SSL_write_ex(tlsConnection, answer.data() + sent,
                                        answer.size() - sent, &bytesSent);
        if (result != 1) {
            throw runtime_error("SSL_write_ex failed, TLS error");
        }
        sent += bytesSent;
    }
}

void ClientSession::startTLS() {
    tlsConnection = SSL_new(tlsContext);
    if (tlsConnection == nullptr) {
        throw runtime_error("SSL_new failed");
    }

    if (SSL_set_fd(tlsConnection, clientFD) != 1) {
        throw runtime_error("SSL_set_fd failed");
    }

    const int result = SSL_accept(tlsConnection);
    if (result != 1) {
        throw runtime_error("SSL_accept failed, TLS error");
    }
}

void ClientSession::shutdownTLS() {
    ERR_clear_error();
    const int result = SSL_shutdown(tlsConnection);

    if (result < 0) {
        throw runtime_error("SSL_shutdown failed, TLS error");
    }
}