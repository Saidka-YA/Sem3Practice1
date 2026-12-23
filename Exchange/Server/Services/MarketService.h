#pragma once

#include "../Configure/ExchangeConfig.h"
#include "../Database/DatabaseClient.h"
#include "../Models/Models.h"

using namespace std;

class MarketService {
  private:
    DatabaseClient &database;

    int findLotID(const Vector<Lot> &lots, const string &name);
    bool pairExists(const Vector<Pair> &pairs, int firstLotID, int secondLotID);

    Vector<Lot> initializeLots(const Vector<string> &names);
    void initializePairs(const Vector<Lot> &lots);

  public:
    explicit MarketService(DatabaseClient &database);
    void initialize(const ExchangeConfig &config);
};
