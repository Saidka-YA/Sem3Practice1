#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <openssl/ssl.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <openssl/err.h>
#include <openssl/x509_vfy.h>
#include <cstdio>
#include <stdexcept>
using namespace std;

class TLSConnection {
private:
    int socketFD = -1;
    shared_ptr<SSL_CTX> context;
    shared_ptr<SSL> connection;

    void connectTCP(const string& host, int port);
    void createTLSContext(const string& certPath);
    void connectTLS(const string& host);

public:
    TLSConnection() = default;
    ~TLSConnection();
    TLSConnection(const TLSConnection&) = delete;
    TLSConnection& operator=(const TLSConnection&) = delete;
    void getConnect(const string& host, int port, const string& certPath);
    void writeAll(const string& data);
    size_t read(char* buffer, size_t capacity);
    void shutdown();
};