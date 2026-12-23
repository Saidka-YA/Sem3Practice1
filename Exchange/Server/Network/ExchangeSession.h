#pragma once

#include "../RequestHandler.h"
#include <openssl/ssl.h>
#include <string>
#include <unistd.h>

using namespace std;

class ExchangeSession {
  private:
    int clientFD;
    RequestHandler handler;
    SSL_CTX *tlsContext;
    SSL *tlsConnection = nullptr;
    string inputValue;

    int parseRequest(HttpRequest &request, bool &closeConnection);
    string makeAnswer(const HttpResponse &response, const string &path) const;
    void sendAnswer(const string &answer);
    void startTLS();

  public:
    ExchangeSession(int clientFD, ExchangeState &state)
        : clientFD(clientFD), handler(state), tlsContext(state.TLScontext.get()) {}

    ~ExchangeSession() {
        if (tlsConnection != nullptr)
            SSL_free(tlsConnection);
        close(clientFD);
    }

    ExchangeSession(const ExchangeSession &) = delete;
    ExchangeSession &operator=(const ExchangeSession &) = delete;

    void runClientSession();
    void shutdownTLS();
};
