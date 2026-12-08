#include "HttpClient.h"
#include "TLSConnection.h"
#include <csignal>
#include <iostream>
#include <string>

using namespace std;

void runConsole(HttpClient& client) {
    string sql;

    while (cout << "sql> " && getline(cin, sql)) {
        if (sql == "exit") {
            return;
        }

        if (sql.find_first_not_of(" \t\r") == string::npos) {
            continue;
        }

        string body;
        bool closeConnection = false;
        const int status = client.execute(sql, body, closeConnection);

        if (status < 200 || status >= 300) {
            cerr << "HTTP " << status << endl;
        }

        cout << body;
        if (!body.empty() && body.back() != '\n') {
            cout << endl;
        }

        if (closeConnection) {
            return;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc != 1 && argc != 3) {
        cerr << "Использование: " << argv[0] << " [адрес путь_к_сертификату]\n";
        return 1;
    }

    const string host = argc == 3 ? argv[1] : "127.0.0.1";
    const string certPath = argc == 3 ? argv[2] : "certs/server.crt";
    int port = 6379;

    try {
        signal(SIGPIPE, SIG_IGN);

        TLSConnection connection;
        connection.getConnect(host, port, certPath);

        HttpClient client(connection, host, to_string(port));
        cout << "Подключено к " << host << ", порт " << port << endl;
        runConsole(client);

        connection.shutdown();
    } catch (const exception& error) {
        cerr << "Ошибка клиента: " << error.what() << endl;
        return 1;
    }

    return 0;
}