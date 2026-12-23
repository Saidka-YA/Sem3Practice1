#include "ExchangeServer.h"
#include "ExchangeSession.h"
#include <arpa/inet.h>
#include <cerrno>
#include <iostream>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <thread>

void runExchangeClient(int clientFD, shared_ptr<ExchangeState> state) {
	const int id = state->logger(true);
	try {
		ExchangeSession session(clientFD, *state);
		session.runClientSession();
		session.shutdownTLS();
	} catch (const exception &error) {
		cerr << "ID " << id << " Client error: " << error.what() << endl;
	}
	state->logger(false, id);
}

void ExchangeServer::runTCPconnection(const shared_ptr<ExchangeState> &state) {
	socketFD = socket(AF_INET, SOCK_STREAM, 0);
	if (socketFD < 0)
		throw runtime_error("socket");

	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_port = htons(port);
	address.sin_addr.s_addr = htonl(INADDR_ANY);

	if (bind(socketFD, reinterpret_cast<const sockaddr *>(&address),
			 sizeof(address)) < 0)
		throw runtime_error("bind");

	if (listen(socketFD, SOMAXCONN) < 0)
		throw runtime_error("listen");

	cout << "Биржа запущена на порту " << port << endl;

	while (true) {
		int clientFD = accept(socketFD, nullptr, nullptr);
		if (clientFD < 0) {
			if (errno == EINTR)
				continue;
			throw runtime_error("accept");
		}

		thread clientThread;
		try {
			clientThread = thread(runExchangeClient, clientFD, state);
		} catch (...) {
			close(clientFD);
			throw;
		}
		clientThread.detach();
	}
}
