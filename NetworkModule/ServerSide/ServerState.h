#pragma once
#include "../../Configure/Configure.h"
#include "../../SQL/SQL.h"
#include "../QueryService.h"
#include <memory>
#include <openssl/ssl.h>
#include <stdexcept>
#include <string>
using namespace std;

struct ServerState {
    ConfigureBD config;
    SQLcommands sql;
    QueryService queries;
    shared_ptr<SSL_CTX> TLScontext;

    ServerState(const string& pathToShema, const string& certPath, const string& keyPath) : sql(config), queries(sql) {
        if (!config.createDirectories(pathToShema)) {
            throw runtime_error ("Не удалось подготовить БД: " + pathToShema);
        }
        loadTLScontext(certPath, keyPath);
    }
private:
    void loadTLScontext(const string& certPath, const string& keyPath) {
        TLScontext.reset(SSL_CTX_new(TLS_server_method()), SSL_CTX_free);

        if (!TLScontext) {
            throw std::runtime_error("Не удалось создать TLS-контекст сервера");
        }

        SSL_CTX* context = TLScontext.get();

        if (SSL_CTX_use_certificate_chain_file(context, certPath.c_str()) != 1) {
            throw std::runtime_error("Не удалось загрузить сертификат");
        }

        if (SSL_CTX_use_PrivateKey_file(context, keyPath.c_str(), SSL_FILETYPE_PEM) != 1) {
            throw std::runtime_error("Не удалось загрузить закрытый ключ");
        }

        if (SSL_CTX_check_private_key(context) != 1) {
            throw std::runtime_error("Закрытый ключ не соответствует сертификату");
        }
    }
};
