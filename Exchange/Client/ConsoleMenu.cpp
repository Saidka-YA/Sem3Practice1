#include "ConsoleMenu.h"
#include <iomanip>
#include <iostream>

string ConsoleMenu::ask(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) throw runtime_error("Ввод завершён");
    return line;
}

void ConsoleMenu::title(const string& name) {
    cout << "\n" << string(62, '=') << "\n"
         << "  EXCHANGE   /   " << name << "\n"
         << string(62, '-') << "\n";
}

void ConsoleMenu::showMenu() {
    if (!client.isAuthorized()) {
        title("Вход");
        cout << "  [1] Авторизация\n  [2] Регистрация\n";
    } else {
        title(client.getUsername() + "   #" + to_string(client.getUserID()));
        cout << "  [1] Баланс             [4] Купить\n"
             << "  [2] Мои ордера         [5] Продать\n"
             << "  [3] Торговые пары      [6] Отменить ордер\n"
             << "  [7] Рынок              [9] Выйти из аккаунта\n";
    }
    cout << "  [0] Выход\n" << string(62, '-') << '\n';
}

map<int, string> ConsoleMenu::getLotNames() {
    map<int, string> lots;
    for (const auto& lot : client.getLots()) {
        lots[lot.at("lot_id").get<int>()] = lot.at("name").get<string>();
    }
    return lots;
}

void ConsoleMenu::showBalance() {
    const auto lots = getLotNames();
    title("Баланс");
    cout << "  Актив             Доступно\n";
    for (const auto& row : client.getBalance()) {
        int id = row.at("lot_id").get<int>();
        cout << "  " << left << setw(18) << lots.at(id)
             << row.at("quantity") << '\n';
    }
}

map<int, string> ConsoleMenu::showPairs() {
    const auto lots = getLotNames();
    map<int, string> pairs;
    title("Торговые пары");
    for (const auto& pair : client.getPairs()) {
        int id = pair.at("pair_id").get<int>();
        string first = lots.at(pair.at("sale_lot_id").get<int>());
        string second = lots.at(pair.at("buy_lot_id").get<int>());
        pairs[id] = first + "/" + second;
        cout << "  [" << id << "] " << pairs[id] << '\n';
    }
    if (pairs.empty()) cout << "  Нет торговых пар\n";
    return pairs;
}

void ConsoleMenu::showOrders(bool mine) {
    title(mine ? "Мои ордера" : "Рынок");
    int count = 0;
    for (const auto& order : client.getOrders()) {
        if (mine && order.at("user_id") != client.getUserID()) continue;
        bool open = order.at("closed") == "";
        if (!mine && !open) continue;

        int pair = order.contains("pair_id")
            ? order.at("pair_id").get<int>() : order.at("lot_id").get<int>();

        cout << "  #" << order.at("order_id")
             << "  Пара #" << pair
             << "  " << order.at("type").get<string>()
             << "  " << order.at("quantity") << " x " << order.at("price")
             << (open ? "  Открыт" : "  Закрыт") << '\n';
        ++count;
    }
    if (!count) cout << "  Нет ордеров\n";
}

void ConsoleMenu::createOrder(const string& type) {
    const auto pairs = showPairs();
    if (pairs.empty()) return;
    int id = positive<int>(ask("  ID пары > "));
    if (!pairs.count(id)) throw invalid_argument("Нет такой пары");

    title((type == "buy" ? "Покупка " : "Продажа ") + pairs.at(id));
    double quantity = positive<double>(ask("  Количество > "));
    double price = positive<double>(ask("  Цена за единицу > "));
    if (!isfinite(quantity * price)) throw invalid_argument("Слишком большая сумма");

    cout << "  Сумма: " << quantity * price << '\n';
    if (ask("  [1] Подтвердить  [0] Назад > ") != "1") return;

    int order = client.createOrder(id, quantity, price, type);
    cout << "  Создан ордер #" << order << '\n';
}

void ConsoleMenu::cancelOrder() {
    showOrders(true);
    int id = positive<int>(ask("  ID ордера > "));
    if (ask("  Отменить #" + to_string(id) + "? [1] Да  [0] Нет > ") != "1") return;
    client.cancelOrder(id);
    cout << "  Ордер отменён\n";
}

void ConsoleMenu::run() {
    while (true) {
        try {
            showMenu();
            string choice = ask("  Выбор > ");
            if (choice == "0") return;

            if (!client.isAuthorized()) {
                if (choice == "1") {
                    client.login(ask("  API-ключ > "));
                } else if (choice == "2") {
                    string key = client.registerUser(ask("  Имя > "));
                    cout << "  Сохраните ключ для входа: " << key << '\n';
                } else {
                    cout << "  Нет такого пункта\n";
                }
                continue;
            }

            if (choice == "4") createOrder("buy");
            else if (choice == "5") createOrder("sell");
            else if (choice == "6") cancelOrder();
            else if (choice == "9") client.logout();
            else if (choice == "1" || choice == "2" ||
                     choice == "3" || choice == "7") {
                do {
                    if (choice == "1") showBalance();
                    if (choice == "2") showOrders(true);
                    if (choice == "3") showPairs();
                    if (choice == "7") showOrders(false);
                } while (ask("  [1] Обновить  [0] Назад > ") == "1");
            } else {
                cout << "  Нет такого пункта\n";
            }
        } catch (const exception& error) {
            if (!cin) {
                cout << '\n';
                return;
            }
            cerr << "  Ошибка: " << error.what() << '\n';
        }
    }
}
