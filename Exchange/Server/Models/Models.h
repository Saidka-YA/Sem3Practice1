#pragma once
#include "Constants.h"
#include <string>
using namespace std;

struct Balance {
	int userID = 0;
	int lotID = 0;
	capacity quantity = 0;
};

struct Lot {
	int lotID = 0;
	string name;
};

enum class OrderType { BUY, SELL };
struct Order {
	int orderID = 0;
	int userID = 0;
	int pairID = 0;
	capacity quantity = 0;
	capacity price = 0;
	OrderType type = OrderType::BUY;
	string closed;

	string getType() const { return type == OrderType::BUY ? "buy" : "sell"; }
	bool isOpen() const { return closed.empty(); }
};

struct Pair {
	int pairID = 0;
	int firstLotID = 0;
	int secondLotID = 0;
};

struct User {
	int userID = 0;
	string username;
	string key;
};
