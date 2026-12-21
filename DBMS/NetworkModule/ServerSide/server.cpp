#include <iostream>
#include "TcpServer.h"
#include "ServerState.h"
#include <exception>

int main() {
    try {
        shared_ptr<ServerState> state = make_shared<ServerState>("schema.json", "certs/server.crt", "certs/server.key");
        TcpServer server(6379);
        server.runTCPconnection(state);
    } catch (const exception& error) {
        cerr << "Server error: " << error.what() << endl;
        return 1;
    }

}
