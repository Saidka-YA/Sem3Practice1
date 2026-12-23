#pragma once
#include "ExchangeClient.h"
#include <map>
#include <string>
#include <cmath>
#include <sstream>
#include <stdexcept>

using namespace std;

class ConsoleMenu {
private:
    ExchangeClient& client;

    template<class T>
    T positive(const string& text) const {
        istringstream stream(text);
        T value;
        char extra;
        if (!(stream >> value) || (stream >> extra) ||
            !isfinite(value) || value <= 0) {
            throw invalid_argument("Введите положительное число");
        }
        return value;
    }

    string ask(const string& prompt);
    void title(const string& name);
    void showMenu();
    map<int, string> getLotNames();
    void showBalance();
    map<int, string> showPairs();
    void showOrders(bool mine);
    void createOrder(const string& type);
    void cancelOrder();

public:
    explicit ConsoleMenu(ExchangeClient& client) : client(client) {}
    void run();
};
