#pragma once

#include "../Database/DatabaseClient.h"

using namespace std;

class OrderService {
  private:
    DatabaseClient &database;
    Pair findPair(int pairID);
    void changeBalance(Vector<Balance> &balances, int userID, int lotID,
                       capacity delta);
    size_t bestMatch(const Order &order, const Vector<Order> &orders);
    void trade(const Pair &pair, Order &order, Order &other,
               Vector<Balance> &balances, Vector<Order> &writes);

  public:
    explicit OrderService(DatabaseClient &database);
    int createOrder(int userID, int pairID, capacity quantity, capacity price,
                    OrderType type);
    bool cancelOrder(int userID, int orderID);
};
