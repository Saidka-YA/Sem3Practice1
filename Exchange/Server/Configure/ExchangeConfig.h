#pragma once
#include "../../../DBMS/struct/Vector.hpp"
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
using json = nlohmann::json;

using namespace std;

class ExchangeConfig {
  private:
	Vector<string> lots;
	string databaseIP;
	int databasePort = 0;
	int serverPort = 8080;
	string databaseCert = "certs/server.crt";
	string serverCert = "certs/exchange.crt";
	string serverKey = "certs/exchange.key";

	void readJSON(const string &path);
	void validate() const;

  public:
	explicit ExchangeConfig(const string &pathToConfig);
	ExchangeConfig(const ExchangeConfig &) = delete;
	ExchangeConfig &operator=(const ExchangeConfig &) = delete;

	const Vector<string> &getLots() const { return lots; }
	const string &getDatabaseIP() const { return databaseIP; }
	int getDatabasePort() const { return databasePort; }
	int getServerPort() const { return serverPort; }
	const string &getDatabaseCert() const { return databaseCert; }
	const string &getServerCert() const { return serverCert; }
	const string &getServerKey() const { return serverKey; }
};
