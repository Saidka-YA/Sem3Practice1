#pragma once

#include "ExchangeState.h"
#include "../../NetworkModule/HTTP/HttpRequest.h"
#include "../../NetworkModule/HTTP/HttpResponse.h"
#include <nlohmann/json.hpp>
#include <string>

using namespace std;
using json = nlohmann::json;

class RequestHandler {
  private:
    ExchangeState &state;

    HttpResponse response(int status, const json &body);
    HttpResponse error(int status, const string &message);
    HttpResponse route(const HttpRequest &request, const json &body);

    json getLots();
    json getPairs();
    json getOrders();
    json getBalances(int userID);
    json createOrder(int userID, const json &body);

    int readID(const json &value);
    capacity readAmount(const json &value);

  public:
    explicit RequestHandler(ExchangeState &state);
    HttpResponse handle(const HttpRequest &request);
};
