#pragma once

#include "../../../NetworkModule/HTTP/HttpRequest.h"

using namespace std;

class ExchangeRequestParser {
  private:
    string trim(const string &text) const;
    string lower(string text) const;
    bool validToken(const string &text) const;
    bool parseRequestLine(const string &line, HttpRequest &request) const;
    bool parseHeader(const string &line, HttpRequest &request) const;
    int readLength(const HttpRequest &request, size_t &length) const;

  public:
    int parse(string &input, HttpRequest &request, bool &closeConnection) const;
};
