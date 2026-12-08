#pragma once
#include <stdexcept>
#include <thread>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <memory>
#include "ServerState.h"
using namespace std;

class TcpServer {
private:
    int socketFD = -1;
    int port;
public:
    explicit TcpServer(int port) : port(port) {}
    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;
    ~TcpServer() {
        if (socketFD >= 0) {
            close(socketFD);
        }
    }
    void runTCPconnection(const shared_ptr<ServerState>& state);
};

