#pragma once
#include "../../DBMS/Configure/Configure.h"
#include "../../DBMS/SQL/SQL.h"
#include "../../DBMS/QueryService.h"
#include <memory>
#include <openssl/ssl.h>
#include <stdexcept>
#include <string>
#include <iostream>
#include <mutex>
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
    int logConnection(bool connected, int id = 0) {
        logMUTEX.lock();

        try {
            if (connected) {
                id = nextClient++;
                activeClients++;
                cout << "ID " << id << " Клиент подключился" << endl;
            } else {
                activeClients--;
                cout << "ID " << id << " Клиент отключился" << endl;
            }

            cout << "Количество подключённых клиентов: "  << activeClients << endl;

        } catch (...) {
            logMUTEX.unlock();
            throw;
        }

        logMUTEX.unlock();
        return id;
    }
private:
    mutex logMUTEX;
    int nextClient = 1;
    size_t activeClients = 0;
    void loadTLScontext(const string& certPath, const string& keyPath) {
        TLScontext.reset(SSL_CTX_new(TLS_server_method()), SSL_CTX_free);

        if (!TLScontext) {
            throw runtime_error("Не удалось создать TLS-контекст сервера");
        }

        SSL_CTX* context = TLScontext.get();

        if (SSL_CTX_use_certificate_chain_file(context, certPath.c_str()) != 1) {
            throw runtime_error("Не удалось загрузить сертификат");
        }

        if (SSL_CTX_use_PrivateKey_file(context, keyPath.c_str(), SSL_FILETYPE_PEM) != 1) {
            throw runtime_error("Не удалось загрузить закрытый ключ");
        }

        if (SSL_CTX_check_private_key(context) != 1) {
            throw runtime_error("Закрытый ключ не соответствует сертификату");
        }
    }
};
