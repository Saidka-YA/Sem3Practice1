#include "ExchangeState.h"
#include "Network/ExchangeServer.h"
#include <csignal>
#include <iostream>
#include <memory>

using namespace std;

int main() {
	try {
		signal(SIGPIPE, SIG_IGN);
		shared_ptr<ExchangeState> state = make_shared<ExchangeState>("config.json");
		ExchangeServer server(state->config.getServerPort());
		server.runTCPconnection(state);
	} catch (const exception &error) {
		cerr << "Exchange error: " << error.what() << endl;
		return 1;
	}
	return 0;
}
