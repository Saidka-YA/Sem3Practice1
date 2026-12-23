#pragma once
#include "../../NetworkModule/Client/TLSConnection.h"
#include "../../NetworkModule/HTTP/HttpRequest.h"
#include "../../NetworkModule/HTTP/HttpResponse.h"
#include <nlohmann/json.hpp>
#include <string>
using namespace std;
using json = nlohmann::json;

class ExchangeClient {
  private:
	TLSConnection &connection;
	string hostHeader;
	string input;
	string userKey;
	string username;
	int userID = 0;

	string makeRequest(const HttpRequest &request) const;
	void readMore();
	size_t readHeaders();
	HttpResponse readResponse();
	HttpResponse execute(const HttpRequest &request);
	json sendRequest(const string &method, const string &path,
					 const json &body = nullptr, bool authRequired = false);

  public:
	ExchangeClient(TLSConnection &connection, const string &host,
				   const string &port);
	ExchangeClient(const ExchangeClient &) = delete;
	ExchangeClient &operator=(const ExchangeClient &) = delete;

	string registerUser(const string &name);
	void login(const string &key);
	void logout();
	bool isAuthorized() const;
	const string &getUsername() const;
	int getUserID() const;
	json getBalance();
	json getLots();
	json getPairs();
	json getOrders();
	int createOrder(int pairID, double quantity, double price,
					const string &type);
	void cancelOrder(int orderID);
};