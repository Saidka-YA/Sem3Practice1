#include "MarketService.h"

MarketService::MarketService(DatabaseClient &database) : database(database) {}

int MarketService::findLotID(const Vector<Lot> &lots, const string &name) {
    for (size_t i = 0; i < lots.Size(); i++) {
        if (lots[i].name == name)
            return lots[i].lotID;
    }
    return 0;
}

bool MarketService::pairExists(const Vector<Pair> &pairs, int firstLotID,
                               int secondLotID) {
    for (size_t i = 0; i < pairs.Size(); i++) {
        const Pair &pair = pairs[i];

        if (pair.firstLotID == firstLotID && pair.secondLotID == secondLotID)
            return true;
        if (pair.firstLotID == secondLotID && pair.secondLotID == firstLotID)
            return true;
    }
    return false;
}

Vector<Lot> MarketService::initializeLots(const Vector<string> &names) {
    Vector<Lot> existingLots = database.getLots();
    Vector<Lot> lots;

    for (size_t i = 0; i < names.Size(); i++) {
        int lotID = findLotID(existingLots, names[i]);
        if (lotID == 0)
            lotID = database.createLot(names[i]);

        lots.pushBack({lotID, names[i]});
    }
    return lots;
}

void MarketService::initializePairs(const Vector<Lot> &lots) {
    Vector<Pair> pairs = database.getPairs();

    for (size_t i = 0; i < lots.Size(); i++) {
        for (size_t j = i + 1; j < lots.Size(); j++) {
            int firstLotID = lots[i].lotID;
            int secondLotID = lots[j].lotID;

            if (!pairExists(pairs, firstLotID, secondLotID))
                database.createPair(firstLotID, secondLotID);
        }
    }
}

void MarketService::initialize(const ExchangeConfig &config) {
    Vector<Lot> lots = initializeLots(config.getLots());
    initializePairs(lots);
}
