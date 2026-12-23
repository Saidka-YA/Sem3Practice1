#include "DatabaseClient.h"

DatabaseClient::DatabaseClient(const ExchangeConfig &config)
	: http(connection, config.getDatabaseIP(),
		   to_string(config.getDatabasePort())) {
	connection.getConnect(config.getDatabaseIP(), config.getDatabasePort(),
						  config.getDatabaseCert());
}

DatabaseClient::~DatabaseClient() {
	try {
		connection.shutdown();
	} catch (const exception &error) {
		cerr << error.what() << endl;
	}
}

string DatabaseClient::execute(const string &sql) {
	if (!usable)
		throw runtime_error("Соединение с СУБД закрыто");

	usable = false;
	HttpResponse response = http.execute(sql);
	usable = !response.closeConnection;

	if (response.status != 200)
		throw runtime_error("СУБД вернула HTTP " + to_string(response.status));
	return response.body;
}

string DatabaseClient::literal(const string &value) {
	string result = "'";
	for (char c : value) {
		if (c == '\r' || c == '\n' || c == '\0')
			throw invalid_argument("Недопустимый символ в значении");
		if (c == '\'')
			result += '\'';
		result += c;
	}
	return result + "'";
}

string DatabaseClient::literal(capacity value) {
	return "'" + to_string(value) + "'";
}

int DatabaseClient::parseID(const string &text) {
	size_t pos = 0;
	int id;

	try {
		id = stoi(text, &pos);
	} catch (const exception &error) {
		throw runtime_error("Некорректный ID от СУБД");
	}

	if (pos != text.size() || id <= 0)
		throw runtime_error("Некорректный ID от СУБД");

	return id;
}

int DatabaseClient::insert(const string &sql) {
	string body = execute(sql);
	if (!body.empty() && body.back() == '\n')
		body.pop_back();
	return parseID(body);
}

string DatabaseClient::readField(const string &line, size_t &i) {
	string field;
	if (i == line.size() || line[i] != '"') {
		while (i < line.size() && line[i] != ',') {
			if (line[i] == '"')
				throw runtime_error("Ошибка CSV");
			field += line[i++];
		}
		return field;
	}

	++i;
	while (i < line.size()) {
		char c = line[i++];
		if (c == '"') {
			if (i == line.size() || line[i] != '"')
				return field;
			++i;
		}
		field += c;
	}
	throw runtime_error("Незакрытые кавычки CSV");
}

Vector<DatabaseClient::Row> DatabaseClient::selectRows(const string &sql,
													   size_t columns) {
	istringstream input(execute(sql));
	Vector<Row> rows;
	string line;
	while (getline(input, line)) {
		Row row;
		size_t i = 0;
		while (true) {
			row.pushBack(readField(line, i));
			if (i == line.size())
				break;
			if (line[i++] != ',')
				throw runtime_error("Ошибка CSV");
		}
		if (row.Size() != columns)
			throw runtime_error("Неверное число колонок в SELECT");
		rows.pushBack(row);
	}
	return rows;
}

int DatabaseClient::createLot(const string &name) {
	return insert("INSERT INTO lot VALUES (" + literal(name) + ")");
}

Vector<Lot> DatabaseClient::getLots() {
	Vector<Row> rows = selectRows("SELECT lot.lot_id,lot.name FROM lot", 2);
	Vector<Lot> lots;
	for (size_t i = 0; i < rows.Size(); ++i)
		lots.pushBack({parseID(rows[i][0]), rows[i][1]});
	return lots;
}

int DatabaseClient::createPair(int first, int second) {
	return insert("INSERT INTO pair VALUES (" + literal(first) +
				  "," + literal(second) + ")");
}

Vector<Pair> DatabaseClient::getPairs() {
	Vector<Row> rows = selectRows(
		"SELECT pair.pair_id,pair.first_lot_id,pair.second_lot_id FROM pair",
		3);
	Vector<Pair> pairs;
	for (size_t i = 0; i < rows.Size(); ++i) {
		const Row &row = rows[i];
		pairs.pushBack({parseID(row[0]), parseID(row[1]), parseID(row[2])});
	}
	return pairs;
}

int DatabaseClient::createUser(const string &name, const string &key) {
	return insert("INSERT INTO user VALUES (" + literal(name) + "," +
				  literal(key) + ")");
}

bool DatabaseClient::findUserByKey(const string &key, User &user) {
	Vector<Row> rows = selectRows(
		"SELECT user.user_id,user.username FROM user WHERE user.key=" +
			literal(key),
		2);
	if (rows.Size() == 0)
		return false;
	if (rows.Size() > 1)
		throw runtime_error("Дубликат ключа пользователя");
	user = User{parseID(rows[0][0]), rows[0][1], key};
	return true;
}

capacity DatabaseClient::parseQuantity(const string &text) {
	if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
		throw runtime_error("Некорректное количество в СУБД");

	try {
		return stoll(text);
	} catch (const out_of_range &) {
		throw runtime_error("Переполнение количества в СУБД");
	}
}

void DatabaseClient::createBalance(const Balance &balance) {
	if (balance.userID <= 0 || balance.lotID <= 0)
		throw invalid_argument("Некорректный ID пользователя или лота");
	if (balance.quantity < 0)
		throw invalid_argument("Отрицательный баланс");

	insert("INSERT INTO user_lot VALUES (" +
		   literal(balance.userID) + "," +
		   literal(balance.lotID) + "," +
		   literal(balance.quantity) + ")");
}

Vector<Balance> DatabaseClient::getBalances(int userID) {
	if (userID <= 0)
		throw invalid_argument("Некорректный ID пользователя");

	Vector<Row> rows = selectRows(
		"SELECT user_lot.lot_id,user_lot.quantity FROM user_lot "
		"WHERE user_lot.user_id=" + literal(userID), 2);

	Vector<Balance> balances;
	for (size_t i = 0; i < rows.Size(); i++) {
		int lotID = parseID(rows[i][0]);
		balances.pushBack({userID, lotID, parseQuantity(rows[i][1])});
	}
	return balances;
}

bool DatabaseClient::findBalance(int userID, int lotID, Balance &balance) {
	if (userID <= 0 || lotID <= 0)
		throw invalid_argument("Некорректный ID пользователя или лота");

	Vector<Row> rows = selectRows(
		"SELECT user_lot.quantity FROM user_lot WHERE user_lot.user_id=" +
			literal(userID) + " AND user_lot.lot_id=" +
			literal(lotID), 1);

	if (rows.Size() == 0)
		return false;
	if (rows.Size() > 1)
		throw runtime_error("Обнаружен дубликат баланса");

	balance = Balance{userID, lotID, parseQuantity(rows[0][0])};
	return true;
}

void DatabaseClient::updateBalance(const Balance &balance) {
	if (balance.userID <= 0 || balance.lotID <= 0)
		throw invalid_argument("Некорректный ID пользователя или лота");
	if (balance.quantity < 0)
		throw invalid_argument("Отрицательный баланс");

	string body = execute("UPDATE user_lot SET quantity=" +
						  literal(balance.quantity) +
						  " WHERE user_id=" + literal(balance.userID) +
						  " AND lot_id=" + literal(balance.lotID));

	if (!body.empty())
		throw runtime_error("Не удалось обновить баланс");
}

Order DatabaseClient::parseOrder(const Row &row) {
	Order order;
	order.orderID = parseID(row[0]);
	order.userID = parseID(row[1]);
	order.pairID = parseID(row[2]);
	order.quantity = parseQuantity(row[3]);
	order.price = parseQuantity(row[4]);

	if (row[5] == "buy")
		order.type = OrderType::BUY;
	else if (row[5] == "sell")
		order.type = OrderType::SELL;
	else
		throw runtime_error("Неизвестный тип ордера в СУБД");

	order.closed = row[6];
	if (order.quantity == 0 || order.price == 0)
		throw runtime_error("Некорректные данные ордера в СУБД");
	return order;
}

Vector<Order> DatabaseClient::selectOrders(const string &condition) {
	string sql = "SELECT order.order_id,order.user_id,order.pair_id,"
				 "order.quantity,order.price,order.type,order.closed FROM order";
	if (!condition.empty())
		sql += " WHERE " + condition;

	Vector<Row> rows = selectRows(sql, 7);
	Vector<Order> orders;
	for (size_t i = 0; i < rows.Size(); i++)
		orders.pushBack(parseOrder(rows[i]));
	return orders;
}

int DatabaseClient::createOrder(const Order &order) {
	if (order.userID <= 0 || order.pairID <= 0)
		throw invalid_argument("Некорректный ID пользователя или пары");
	if (order.quantity <= 0 || order.price <= 0)
		throw invalid_argument("Некорректное количество или цена");

	return insert("INSERT INTO order VALUES (" +
				  literal(order.userID) + "," +
				  literal(order.pairID) + "," +
				  literal(order.quantity) + "," +
				  literal(order.price) + "," +
				  literal(order.getType()) + "," + literal(order.closed) + ")");
}

Vector<Order> DatabaseClient::getOrders() {
	return selectOrders("");
}

Vector<Order> DatabaseClient::getOpenOrders(int pairID) {
	if (pairID <= 0)
		throw invalid_argument("Некорректный ID торговой пары");
	return selectOrders("order.pair_id=" + literal(pairID) +
						" AND order.closed=''");
}

bool DatabaseClient::findOrder(int orderID, Order &order) {
	if (orderID <= 0)
		throw invalid_argument("Некорректный ID ордера");

	Vector<Order> orders = selectOrders("order.order_id=" + literal(orderID));
	if (orders.Size() == 0)
		return false;

	order = orders[0];
	return true;
}

void DatabaseClient::closeOrder(const Order &order) {
	if (order.orderID <= 0)
		throw invalid_argument("Некорректный ID ордера");
	if (order.quantity <= 0 || order.price <= 0)
		throw invalid_argument("Некорректное количество или цена");
	if (order.closed.empty())
		throw invalid_argument("Не указано время закрытия ордера");

	string body = execute("UPDATE order SET quantity=" +
						  literal(order.quantity) +
						  ",price=" + literal(order.price) +
						  ",closed=" + literal(order.closed) +
						  " WHERE order_id=" + literal(order.orderID) +
						  " AND closed=''");
	if (!body.empty())
		throw runtime_error("Ордер не найден или уже закрыт");
}

bool DatabaseClient::deleteOrder(int orderID, int userID) {
	if (orderID <= 0 || userID <= 0)
		throw invalid_argument("Некорректный ID ордера или пользователя");

	string body = execute("DELETE FROM order WHERE order_id=" +
						  literal(orderID) +
						  " AND user_id=" + literal(userID) +
						  " AND closed=''");
	if (body.empty())
		return true;
	if (body == "DELETE: no matching rows in table order\n")
		return false;
	throw runtime_error("Ошибка удаления ордера");
}
