#include "ExchangeConfig.h"

ExchangeConfig::ExchangeConfig(const string &pathToConfig) {
	readJSON(pathToConfig);
	validate();
}

void ExchangeConfig::readJSON(const string &path) {
	ifstream file(path);
	if (!file)
		throw runtime_error("Cannot open config: " + path);

	json config;
	try {
		config = json::parse(file);
	} catch (const json::parse_error &error) {
		throw runtime_error("Invalid JSON in " + path + ": " + error.what());
	}

	if (!config.is_object()) {
		throw runtime_error("Config root must be an object");
	}

	if (!config.at("lots").is_array()) {
		throw runtime_error("lots must be an array");
	}

	for (const json &item : config.at("lots")) {
		if (!item.is_string())
			throw runtime_error("Lot must be a string");
		string name = item.get<string>();
		for (char &ch : name) {
			if (ch >= 'a' && ch <= 'z')
				ch -= 'a' - 'A';
		}
		lots.pushBack(name);
	}

	for (const string field :
		 {"database_ip", "database_cert", "server_cert", "server_key"}) {
		if (!config.contains(field))
			continue;
		const json &value = config.at(field);
		if (!value.is_string() ||
			value.get<string>().find_first_not_of(" \t\r\n") == string::npos) {
			throw runtime_error("Expected non-empty string: " + field);
		}
	}

	for (const string field : {"database_port", "server_port"}) {
		if (!config.contains(field))
			continue;
		const json &port = config.at(field);
		if (!port.is_number_integer() || port < 1 || port > 65535) {
			throw runtime_error("Invalid port: " + field);
		}
	}

	databaseIP = config.at("database_ip").get<string>();
	databasePort = config.at("database_port").get<int>();
	serverPort = config.value("server_port", serverPort);
	databaseCert = config.value("database_cert", databaseCert);
	serverCert = config.value("server_cert", serverCert);
	serverKey = config.value("server_key", serverKey);
}

void ExchangeConfig::validate() const {
	if (lots.Size() < 2)
		throw runtime_error("At least two lots required");

	for (size_t i = 0; i < lots.Size(); ++i) {
		const string &name = lots[i];
		if (name.empty() || name.find_first_of(" \t\r\n") != string::npos) {
			throw runtime_error("Empty lot name or whitespace in lot");
		}
		for (size_t j = 0; j < i; ++j) {
			if (lots[j] == name)
				throw runtime_error("Duplicate lot: " + name);
		}
	}
}
