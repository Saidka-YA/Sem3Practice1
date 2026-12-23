#pragma once
#include "../ExchangeState.h"
#include <memory>
#include <unistd.h>
using namespace std;

class ExchangeServer {
  private:
	int socketFD = -1;
	int port;

  public:
	explicit ExchangeServer(int port) : port(port) {}
	ExchangeServer(const ExchangeServer &) = delete;
	ExchangeServer &operator=(const ExchangeServer &) = delete;
	~ExchangeServer() {
		if (socketFD >= 0) {
			close(socketFD);
		}
	}
	void runTCPconnection(const shared_ptr<ExchangeState> &state);
};
