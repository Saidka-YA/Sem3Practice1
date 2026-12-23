#pragma once

#include "Configure/ExchangeConfig.h"
#include "Database/DatabaseClient.h"
#include "Services/MarketService.h"
#include "Services/OrderService.h"
#include "Services/UserService.h"
#include <iostream>
#include <memory>
#include <mutex>
#include <openssl/ssl.h>
#include <stdexcept>

using namespace std;

struct ExchangeState {
    ExchangeConfig config;
    DatabaseClient database;
    MarketService market;
    UserService users;
    OrderService orders;
    shared_ptr<SSL_CTX> TLScontext;
    mutex MUTEX;

    explicit ExchangeState(const string &configPath, ostream &output = cout)
        : config(configPath), database(config), market(database),
          users(database), orders(database), output(output) {
        loadTLScontext();
        market.initialize(config);
    }

    int logger(bool connected, int id = 0) {
        lock_guard<mutex> lock(logMUTEX);
        if (connected) {
            id = nextClient++;
            activeClients++;
            output << "ID " << id << " Клиент подключился" << endl;
        } else {
            activeClients--;
            output << "ID " << id << " Клиент отключился" << endl;
        }
        output << "Количество подключённых клиентов: " << activeClients << endl;
        return id;
    }

  private:
    ostream &output;
    mutex logMUTEX;
    int nextClient = 1;
    size_t activeClients = 0;

    void loadTLScontext() {
        TLScontext.reset(SSL_CTX_new(TLS_server_method()), SSL_CTX_free);
        if (!TLScontext)
            throw runtime_error("Не удалось создать TLS-контекст биржи");

        SSL_CTX *context = TLScontext.get();
        if (SSL_CTX_use_certificate_chain_file(
                context, config.getServerCert().c_str()) != 1)
            throw runtime_error("Не удалось загрузить сертификат биржи");

        if (SSL_CTX_use_PrivateKey_file(context, config.getServerKey().c_str(),
                                        SSL_FILETYPE_PEM) != 1)
            throw runtime_error("Не удалось загрузить закрытый ключ биржи");

        if (SSL_CTX_check_private_key(context) != 1)
            throw runtime_error("Закрытый ключ не соответствует сертификату");
    }
};
