#pragma once

#include "../../../NetworkModule/Client/HttpClient.h"
#include "../Configure/ExchangeConfig.h"
#include "../Models/Models.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

class DatabaseClient {
  private:
	using Row = Vector<string>;
	TLSConnection connection;
	HttpClient http;
	bool usable = true;

	string readField(const string &line, size_t &i);
	string execute(const string &sql);
	string literal(const string &value);
	string literal(capacity value);
	int parseID(const string &text);
	capacity parseQuantity(const string &text);
	int insert(const string &sql);
	Vector<Row> selectRows(const string &sql, size_t columns);
	Order parseOrder(const Row &row);
	Vector<Order> selectOrders(const string &condition);

  public:
	explicit DatabaseClient(const ExchangeConfig &config);
	~DatabaseClient();

	int createLot(const string &name);
	Vector<Lot> getLots();

	int createPair(int first, int second);
	Vector<Pair> getPairs();

	int createUser(const string &name, const string &key);
	bool findUserByKey(const string &key, User &user);

	void createBalance(const Balance &balance);
	Vector<Balance> getBalances(int userID);
	bool findBalance(int userID, int lotID, Balance &balance);
	void updateBalance(const Balance &balance);

	int createOrder(const Order &order);
	Vector<Order> getOrders();
	Vector<Order> getOpenOrders(int pairID);
	bool findOrder(int orderID, Order &order);
	void closeOrder(const Order &order);
	bool deleteOrder(int orderID, int userID);
};
