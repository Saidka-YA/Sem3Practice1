#include "ConsoleMenu.h"
#include <csignal>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 4) {
        cerr << "Запуск: " << argv[0] << " IP PORT CERT\n";
        return 1;
    }
    try {
        signal(SIGPIPE, SIG_IGN);
        string host = argv[1];
        string portText = argv[2];
        if (portText.empty() || portText.find_first_not_of("0123456789") != string::npos) {
            throw invalid_argument("Неверный порт");
        }
        int port = stoi(portText);
        if (port < 1 || port > 65535) throw invalid_argument("Неверный порт");
        TLSConnection connection;
        connection.getConnect(host, port, argv[3]);
        ExchangeClient client(connection, host, to_string(port));
        ConsoleMenu menu(client);
        menu.run();
        connection.shutdown();
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
