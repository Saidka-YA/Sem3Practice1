#include "HttpClient.h"
#include "TLSConnection.h"
#include <csignal>
#include <iostream>
#include <string>

using namespace std;

void runConsole(HttpClient &client) {
	string sql;

	while (cout << "sql> " && getline(cin, sql)) {
		if (sql == "exit") {
			return;
		}

		if (sql.find_first_not_of(" \t\r") == string::npos) {
			continue;
		}

		const HttpResponse response = client.execute(sql);

		if (response.status < 200 || response.status >= 300) {
			cerr << "HTTP " << response.status << endl;
		}

		cout << response.body;
		if (!response.body.empty() && response.body.back() != '\n') {
			cout << endl;
		}

		if (response.closeConnection) {
			return;
		}
	}
}

int main(int argc, char *argv[]) {
	if (argc != 1 && argc != 3 && argc != 4) {
		cerr << "Использование: " << argv[0] << " [адрес путь_к_сертификату [порт]]\n";
		return 1;
	}

	const string host = argc >= 3 ? argv[1] : "127.0.0.1";
	const string certPath = argc >= 3 ? argv[2] : "certs/server.crt";
	int port = 6379;

	try {
		if (argc == 4) {
			string text = argv[3];
			if (text.empty() ||
				text.find_first_not_of("0123456789") != string::npos)
				throw invalid_argument("Неверный порт");
			port = stoi(text);
			if (port < 1 || port > 65535)
				throw invalid_argument("Неверный порт");
		}
		signal(SIGPIPE, SIG_IGN);

		TLSConnection connection;
		connection.getConnect(host, port, certPath);

		HttpClient client(connection, host, to_string(port));
		cout << "Подключено к " << host << ", порт " << port << endl;
		runConsole(client);

		connection.shutdown();
	} catch (const exception &error) {
		cerr << "Ошибка клиента: " << error.what() << endl;
		return 1;
	}

	return 0;
}