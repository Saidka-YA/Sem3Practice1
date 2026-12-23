#include "ExchangeClient.h"
#include "../../NetworkModule/Client/HttpResponseParser.h"
#include <sstream>
#include <stdexcept>

ExchangeClient::ExchangeClient(TLSConnection &connection, const string &host,
							   const string &port)
	: connection(connection), hostHeader(host + ":" + port) {}

string ExchangeClient::makeRequest(const HttpRequest &request) const {
	ostringstream result;

	result << request.method << " " << request.path << " HTTP/1.1\r\n";

	result << "Host: " << hostHeader << "\r\n";

	for (const auto &[name, value] : request.headers) {
		result << name << ": " << value << "\r\n";
	}

	if (!request.body.empty() || request.method == "POST") {
		result << "Content-Length: " << request.body.size() << "\r\n";
	}

	result << "\r\n";
	result << request.body;

	return result.str();
}

void ExchangeClient::readMore() {
	char localBuffer[4096];
	const size_t bytesRead = connection.read(localBuffer, sizeof(localBuffer));

	if (bytesRead == 0) {
		throw runtime_error("Сервер закрыл соединение до конца ответа");
	}

	input.append(localBuffer, bytesRead);
}

size_t ExchangeClient::readHeaders() {
	const size_t maxHeaders = 8192;
	size_t headerEnd = input.find("\r\n\r\n");

	while (headerEnd == string::npos) {
		if (input.size() >= maxHeaders) {
			throw runtime_error("Слишком большие заголовки ответа");
		}

		readMore();
		headerEnd = input.find("\r\n\r\n");
	}

	const size_t bodyStart = headerEnd + 4;
	if (bodyStart > maxHeaders) {
		throw runtime_error("Слишком большие заголовки ответа");
	}

	return headerEnd;
}

HttpResponse ExchangeClient::readResponse() {
	const size_t headerEnd = readHeaders();
	const size_t bodyStart = headerEnd + 4;
	HttpResponseParser parser;
	const ResponseHeaders headers =
		parser.parseHeaders(input.substr(0, headerEnd));

	while (input.size() - bodyStart < headers.contentLength) {
		readMore();
	}

	HttpResponse response;
	response.status = headers.status;
	response.closeConnection = headers.closeConnection;
	response.body = input.substr(bodyStart, headers.contentLength);
	input.erase(0, bodyStart + headers.contentLength);

	return response;
}

HttpResponse ExchangeClient::execute(const HttpRequest &request) {
	connection.writeAll(makeRequest(request));
	return readResponse();
}

json ExchangeClient::sendRequest(const string &method, const string &path,
								 const json &body, bool authRequired) {
	HttpRequest request;

	request.method = method;
	request.path = path;

	if (!body.is_null()) {
		request.body = body.dump();
		request.headers["Content-Type"] = "application/json";
	}

	if (authRequired) {
		if (!isAuthorized()) {
			throw runtime_error("Необходима авторизация");
		}

		request.headers["X-USER-KEY"] = userKey;
	}

	const HttpResponse response = execute(request);

	if (response.status < 200 || response.status >= 300) {
		string message = "HTTP " + to_string(response.status);

		if (!response.body.empty()) {
			json error = json::parse(response.body, nullptr, false);

			if (error.is_object() && error.contains("error") &&
				error["error"].is_string()) {

				message += ": " + error["error"].get<string>();
			}
		}

		throw runtime_error(message);
	}

	if (response.body.empty()) {
		return nullptr;
	}

	return json::parse(response.body);
}

string ExchangeClient::registerUser(const string &name) {
	if (name.empty()) {
		throw invalid_argument("Имя пользователя не может быть пустым");
	}

	json body;

	body["username"] = name;

	const json response = sendRequest("POST", "/user", body);

	return response.at("key").get<string>();
}

void ExchangeClient::login(const string &key) {
	if (key.empty()) {
		throw invalid_argument("Пустой ключ пользователя");
	}

	for (unsigned char ch : key) {
		if (ch <= ' ' || ch == 127) {
			throw invalid_argument("Некорректный ключ пользователя");
		}
	}

	HttpRequest request;

	request.method = "GET";
	request.path = "/user";
	request.headers["X-USER-KEY"] = key;

	const HttpResponse response = execute(request);

	if (response.status == 401) {
		throw runtime_error("Неверный ключ пользователя");
	}

	if (response.status != 200) {
		throw runtime_error("Ошибка авторизации: HTTP " +
							to_string(response.status));
	}

	const json data = json::parse(response.body);

	const int id = data.at("user_id").get<int>();
	const string name = data.at("username").get<string>();

	userKey = key;
	userID = id;
	username = name;
}

void ExchangeClient::logout() {
	userKey.clear();
	username.clear();
	userID = 0;
}

bool ExchangeClient::isAuthorized() const { return !userKey.empty(); }

const string &ExchangeClient::getUsername() const { return username; }

int ExchangeClient::getUserID() const { return userID; }

json ExchangeClient::getBalance() {
	return sendRequest("GET", "/balance", nullptr, true);
}

json ExchangeClient::getLots() { return sendRequest("GET", "/lot"); }

json ExchangeClient::getPairs() { return sendRequest("GET", "/pair"); }

json ExchangeClient::getOrders() { return sendRequest("GET", "/order"); }

int ExchangeClient::createOrder(int pairID, double quantity, double price,
								const string &type) {
	if (pairID <= 0) {
		throw invalid_argument("Некорректный ID торговой пары");
	}

	if (quantity <= 0 || price <= 0) {
		throw invalid_argument("Количество и цена должны быть положительными");
	}

	if (type != "buy" && type != "sell") {
		throw invalid_argument("Некорректный тип ордера");
	}

	json body;

	body["pair_id"] = pairID;
	body["quantity"] = quantity;
	body["price"] = price;
	body["type"] = type;

	const json response = sendRequest("POST", "/order", body, true);

	return response.at("order_id").get<int>();
}

void ExchangeClient::cancelOrder(int orderID) {
	if (orderID <= 0) {
		throw invalid_argument("Некорректный ID ордера");
	}

	json body;

	body["order_id"] = orderID;

	sendRequest("DELETE", "/order", body, true);
}