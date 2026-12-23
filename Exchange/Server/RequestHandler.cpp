#include "RequestHandler.h"
#include "Utils/Money.h"
#include <climits>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

RequestHandler::RequestHandler(ExchangeState &state) : state(state) {}

HttpResponse RequestHandler::response(int status, const json &body) {
    return {status, body.dump(), false};
}

HttpResponse RequestHandler::error(int status, const string &message) {
    return response(status, {{"error", message}});
}

int RequestHandler::readID(const json &value) {
    if (!value.is_number_integer() || value < 1 || value > INT_MAX)
        throw invalid_argument("Некорректный ID");
    return value.get<int>();
}

capacity RequestHandler::readAmount(const json &value) {
    if (!value.is_number() || value <= 0)
        throw invalid_argument("Ожидалось положительное число");

    string text = value.dump();
    if (text.find_first_of("eE") == string::npos)
        return parseAmount(text);

    // Например, 1e-8 нужно передать в parseAmount как 0.00000001.
    ostringstream stream;
    stream.imbue(locale::classic());
    stream << fixed << setprecision(DECIMAL_PLACES) << value.get<double>();
    text = stream.str();
    if (json::parse(text) != value)
        throw invalid_argument("Слишком много знаков после точки");
    return parseAmount(text);
}

json RequestHandler::getLots() {
    Vector<Lot> lots = state.database.getLots();
    json result = json::array();
    for (size_t i = 0; i < lots.Size(); i++)
        result.push_back({{"lot_id", lots[i].lotID}, {"name", lots[i].name}});
    return result;
}

json RequestHandler::getPairs() {
    Vector<Pair> pairs = state.database.getPairs();
    json result = json::array();
    for (size_t i = 0; i < pairs.Size(); i++) {
        result.push_back({{"pair_id", pairs[i].pairID},
                          {"sale_lot_id", pairs[i].firstLotID},
                          {"buy_lot_id", pairs[i].secondLotID}});
    }
    return result;
}

json RequestHandler::getBalances(int userID) {
    Vector<Balance> balances = state.database.getBalances(userID);
    json result = json::array();
    for (size_t i = 0; i < balances.Size(); i++) {
        result.push_back({{"lot_id", balances[i].lotID},
                          {"quantity", json::parse(formatAmount(balances[i].quantity))}});
    }
    return result;
}

json RequestHandler::getOrders() {
    Vector<Order> orders = state.database.getOrders();
    json result = json::array();
    for (size_t i = 0; i < orders.Size(); i++) {
        const Order &order = orders[i];
        result.push_back({{"order_id", order.orderID},
                          {"user_id", order.userID},
                          {"lot_id", order.pairID},
                          {"quantity", json::parse(formatAmount(order.quantity))},
                          {"price", json::parse(formatAmount(order.price))},
                          {"type", order.getType()},
                          {"closed", order.closed}});
    }
    return result;
}

json RequestHandler::createOrder(int userID, const json &body) {
    int pairID = readID(body.at("pair_id"));
    capacity quantity = readAmount(body.at("quantity"));
    capacity price = readAmount(body.at("price"));
    string type = body.at("type").get<string>();
    OrderType orderType;
    if (type == "buy")
        orderType = OrderType::BUY;
    else if (type == "sell")
        orderType = OrderType::SELL;
    else
        throw invalid_argument("Неизвестный тип ордера");

    int orderID = state.orders.createOrder(userID, pairID, quantity, price, orderType);
    return {{"order_id", orderID}};
}

HttpResponse RequestHandler::route(const HttpRequest &request, const json &body) {
    const string &method = request.method;
    const string &path = request.path;

    if (path == "/lot" && method == "GET")
        return response(200, getLots());
    if (path == "/pair" && method == "GET")
        return response(200, getPairs());
    if (path == "/order" && method == "GET")
        return response(200, getOrders());
    if (path == "/user" && method == "POST") {
        string username = body.at("username").get<string>();
        return response(200, {{"key", state.users.registerUser(username)}});
    }

    if (path != "/user" && path != "/balance" && path != "/order" &&
        path != "/lot" && path != "/pair")
        return error(404, "Ресурс не найден");

    bool profile = (path == "/user" || path == "/balance") && method == "GET";
    bool trade = path == "/order" && (method == "POST" || method == "DELETE");
    if (!profile && !trade)
        return error(405, "Метод не поддерживается");

    // Парсер сессии приводит имена заголовков к нижнему регистру.
    if (!request.headers.count("x-user-key"))
        return error(401, "Отсутствует API-ключ");

    User user;
    if (!state.users.authorize(request.headers.at("x-user-key"), user))
        return error(401, "Неверный API-ключ");

    if (path == "/user")
        return response(200, {{"user_id", user.userID}, {"username", user.username}});
    if (path == "/balance")
        return response(200, getBalances(user.userID));
    if (method == "POST")
        return response(200, createOrder(user.userID, body));

    int orderID = readID(body.at("order_id"));
    if (!state.orders.cancelOrder(user.userID, orderID))
        return error(404, "Открытый ордер не найден");
    return response(200, json::object());
}

HttpResponse RequestHandler::handle(const HttpRequest &request) {
    try {
        json body;
        if (!request.body.empty())
            body = json::parse(request.body);

        lock_guard<mutex> lock(state.MUTEX);
        return route(request, body);
    } catch (const json::exception &) {
        return error(400, "Некорректный JSON или параметры запроса");
    } catch (const invalid_argument &err) {
        return error(400, err.what());
    } catch (const out_of_range &) {
        return error(400, "Значение вне допустимого диапазона");
    } catch (const overflow_error &) {
        return error(400, "Слишком большое значение");
    } catch (const exception &err) {
        cerr << "Exchange error: " << err.what() << endl;
        return error(500, "Внутренняя ошибка сервера");
    }
}
