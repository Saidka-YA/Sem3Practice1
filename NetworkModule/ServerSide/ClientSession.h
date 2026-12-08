#pragma once
#include <cstddef>
#include <iostream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <unistd.h>
#include "../QueryService.h"
#include <openssl/ssl.h>
#include <openssl/err.h>
using namespace std;

class ClientSession {
private:
    int clientFD;
    QueryService& queries;
    SSL_CTX* tlsContext;
    SSL* tlsConnection = nullptr;
    string inputValue;
    int parseRequest(string& command, bool& closeConnection);
    void sendAnswer(int& status, const string& text, bool closeConnection);
    void startTLS();
public:
    explicit ClientSession(int clientFD, QueryService& queries, SSL_CTX* context) 
                           : clientFD(clientFD), queries(queries), tlsContext(context) {}
    ~ClientSession() {
        if (tlsConnection != nullptr) {
            SSL_free(tlsConnection);
        }
        close(clientFD);
    }
    ClientSession(const ClientSession&) = delete;
    ClientSession& operator=(const ClientSession&) = delete;
    void runClientSession();
    void shutdownTLS();
};