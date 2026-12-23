#include "OrderService.h"
#include "../Utils/Money.h"
#include <algorithm>
#include <ctime>
#include <stdexcept>

OrderService::OrderService(DatabaseClient &database) : database(database) {}

Pair OrderService::findPair(int pairID) {
    Vector<Pair> pairs = database.getPairs();
    for (size_t i = 0; i < pairs.Size(); i++)
        if (pairs[i].pairID == pairID)
            return pairs[i];
    throw invalid_argument("Пара не найдена");
}

void OrderService::changeBalance(Vector<Balance> &balances, int userID,
                                 int lotID, capacity delta) {
    size_t i = 0;
    while (i < balances.Size() &&
           (balances[i].userID != userID || balances[i].lotID != lotID))
        i++;

    if (i == balances.Size()) {
        Balance balance;
        if (!database.findBalance(userID, lotID, balance))
            throw runtime_error("Баланс не найден");
        balances.pushBack(balance);
    }

    capacity &value = balances[i].quantity;
    if (delta < -value)
        throw invalid_argument("Недостаточно средств");
    if (delta > INT64_MAX - value)
        throw overflow_error("Переполнение баланса");
    value += delta;
}

size_t OrderService::bestMatch(const Order &order,
                               const Vector<Order> &orders) {
    size_t best = orders.Size();
    bool buy = order.type == OrderType::BUY;
    for (size_t i = 0; i < orders.Size(); i++) {
        const Order &other = orders[i];
        if (!other.isOpen() || other.type == order.type ||
            other.userID == order.userID)
            continue;
        if (buy ? other.price > order.price : other.price < order.price)
            continue;
        if (best == orders.Size()) {
            best = i;
            continue;
        }
        const Order &current = orders[best];
        bool better =
            buy ? other.price < current.price : other.price > current.price;
        if (better ||
            (other.price == current.price && other.orderID < current.orderID))
            best = i;
    }
    return best;
}

void OrderService::trade(const Pair &pair, Order &order, Order &other,
                         Vector<Balance> &balances, Vector<Order> &writes) {
    const Order &buy = order.type == OrderType::BUY ? order : other;
    const Order &sell = order.type == OrderType::SELL ? order : other;
    capacity qty = min(buy.quantity, sell.quantity);
    capacity price = sell.price;
    capacity cost = calculateCost(qty, price);
    // Возвращаем разницу между резервом, оплатой и резервом остатка.
    capacity refund = calculateCost(buy.quantity, buy.price) - cost;
    if (buy.quantity > qty)
        refund -= calculateCost(buy.quantity - qty, buy.price);

    changeBalance(balances, buy.userID, pair.firstLotID, qty);
    changeBalance(balances, sell.userID, pair.secondLotID, cost);
    if (refund > 0)
        changeBalance(balances, buy.userID, pair.secondLotID, refund);

    Order remainder = other;
    remainder.orderID = 0;
    remainder.quantity -= qty;

    other.quantity = qty;
    other.price = price;
    other.closed = to_string(time(nullptr));
    writes.pushBack(other);

    Order filled = order;
    filled.quantity = qty;
    filled.price = price;
    filled.closed = other.closed;
    writes.pushBack(filled);

    if (remainder.quantity > 0)
        writes.pushBack(remainder);
    order.quantity -= qty;
}

int OrderService::createOrder(int userID, int pairID, capacity quantity,
                              capacity price, OrderType type) {
    Pair pair = findPair(pairID);
    Order order{0, userID, pairID, quantity, price, type, ""};
    Vector<Balance> balances;
    Vector<Order> writes;
    capacity cost = calculateCost(quantity, price);
    if (type == OrderType::BUY)
        changeBalance(balances, userID, pair.secondLotID, -cost);
    else
        changeBalance(balances, userID, pair.firstLotID, -quantity);

    Vector<Order> orders = database.getOpenOrders(pairID);
    while (order.quantity > 0) {
        size_t i = bestMatch(order, orders);
        if (i == orders.Size())
            break;
        trade(pair, order, orders[i], balances, writes);
    }
    if (order.quantity > 0)
        writes.pushBack(order);

    for (size_t i = 0; i < balances.Size(); i++)
        database.updateBalance(balances[i]);

    int id = 0;
    for (size_t i = 0; i < writes.Size(); i++) {
        const Order &item = writes[i];
        if (item.orderID != 0) {
            database.closeOrder(item);
        } else {
            int created = database.createOrder(item);
            if (item.userID == userID && (id == 0 || item.isOpen()))
                id = created;
        }
    }
    return id;
}

bool OrderService::cancelOrder(int userID, int orderID) {
    Order order;
    if (!database.findOrder(orderID, order) || order.userID != userID ||
        !order.isOpen())
        return false;
    Pair pair = findPair(order.pairID);
    Vector<Balance> balances;
    if (order.type == OrderType::BUY)
        changeBalance(balances, userID, pair.secondLotID,
                      calculateCost(order.quantity, order.price));
    else
        changeBalance(balances, userID, pair.firstLotID, order.quantity);
    if (!database.deleteOrder(orderID, userID))
        return false;
    database.updateBalance(balances[0]);
    return true;
}
