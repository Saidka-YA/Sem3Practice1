#include "TLSConnection.h"

TLSConnection::~TLSConnection() {
    connection.reset();
    context.reset();

    if (socketFD >= 0) {
        close(socketFD);
    }
}

void TLSConnection::getConnect(const string& host, int port, const string& certPath) {
    if (socketFD >= 0) {
        throw runtime_error("Соединение уже открыто");
    }

    createTLSContext(certPath);
    connectTCP(host, port);
    connectTLS(host);
}

void TLSConnection::connectTCP(const string& host, int port) {

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &address.sin_addr) != 1) {
        throw runtime_error("Некорректный IPv4-адрес");
    }

    socketFD = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFD < 0) {
        throw runtime_error("Не удалось создать сокет");
    }

    if (connect(socketFD, reinterpret_cast<const sockaddr*>(&address),sizeof(address)) < 0) {
        throw runtime_error("Не удалось подключиться к серверу");
    }
}

void TLSConnection::createTLSContext(const string& certPath) {
    context.reset(SSL_CTX_new(TLS_client_method()), SSL_CTX_free);
    if (!context) {
        throw runtime_error("SSL_CTX_new failed");
    }

    if (SSL_CTX_load_verify_locations(context.get(), certPath.c_str(), nullptr) != 1) {
        throw runtime_error("Не удалось загрузить сертификат: " + certPath);
    }

    SSL_CTX_set_verify(context.get(), SSL_VERIFY_PEER, nullptr);
}

void TLSConnection::connectTLS(const string& host) {
    connection.reset(SSL_new(context.get()), SSL_free);
    if (!connection) {
        throw runtime_error("SSL_new failed");
    }

    SSL* ssl = connection.get();

    if (X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(ssl), host.c_str()) != 1) {
        throw runtime_error("Не удалось настроить проверку IP сервера");
    }

    if (SSL_set_fd(ssl, socketFD) != 1) {
        throw runtime_error("SSL_set_fd failed");
    }

    ERR_clear_error();
    const int result = SSL_connect(ssl);
    if (result != 1) {
        ERR_print_errors_fp(stderr);
        throw runtime_error("SSL_connect failed");
    }
}

void TLSConnection::writeAll(const string& data) {
    SSL* ssl = connection.get();
    size_t sent = 0;

    while (sent < data.size()) {
        size_t sended = 0;

        const int result = SSL_write_ex(ssl, data.data() + sent, data.size() - sent, &sended);

        if (result != 1) {
            throw runtime_error("Ошибка записи TLS");
        }

        sent += sended;
    }
}

size_t TLSConnection::read(char* buffer, size_t capacity) {
    SSL* ssl = connection.get();
    size_t alreadyGet = 0;

    ERR_clear_error();
    const int result = SSL_read_ex(ssl, buffer, capacity, &alreadyGet);
    if (result == 1) {
        return alreadyGet;
    }

    const int error = SSL_get_error(ssl, result);
    if (error == SSL_ERROR_ZERO_RETURN) {
        return 0;
    }

    throw runtime_error("Ошибка чтения TLS");
}

void TLSConnection::shutdown() {
    SSL* ssl = connection.get();

    const int result = SSL_shutdown(ssl);
    if (result < 0) {
        throw runtime_error("Ошибка закрытия TLS");
    }
}