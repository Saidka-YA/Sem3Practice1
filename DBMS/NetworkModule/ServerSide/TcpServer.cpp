#include "TcpServer.h"
#include "ClientSession.h"
#include "ServerState.h"
#include <memory>
#include <stdexcept>

void runClient(int clientFD, shared_ptr<ServerState> state) {
    const int id = state->logConnection(true);

    try {
        ClientSession session(clientFD, state->queries, state->TLScontext.get());

        session.runClientSession();
        session.shutdownTLS();

    } catch (const exception& error) {
        cerr << "ID " << id << " Client error: "  << error.what() << endl;
    }

    state->logConnection(false, id);
}

void TcpServer::runTCPconnection(const shared_ptr<ServerState>& state) {
    socketFD = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFD < 0) {
        throw runtime_error("socket");
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(socketFD, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) < 0) {
        throw runtime_error("bind");
    }
    if (listen(socketFD, SOMAXCONN) < 0) {
        throw runtime_error("listen");
    }

    int countClients = 0;
    while (true) {
        int clientFD = accept(socketFD, nullptr, nullptr);
        if (clientFD < 0) {
            throw runtime_error("accept");
        }
        
        countClients++;
        cout << "Клиент подключился\n";
        cout << "Количество подключённых клиентов: " << countClients << endl;

        thread clientThread;
        try {
            clientThread = thread(runClient, clientFD, state);
        } catch (...) {
            close(clientFD);
            countClients--;
            throw;
        }

        clientThread.detach();
    }
}

