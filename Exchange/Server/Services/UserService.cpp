#include "UserService.h"
#include <openssl/rand.h>
#include <stdexcept>

UserService::UserService(DatabaseClient &database) : database(database) {}

string UserService::generateKey() {
    unsigned char bytes[KEY_SIZE];

    if (RAND_bytes(bytes, KEY_SIZE) != 1)
        throw runtime_error("Ошибка генерации API-ключа");

    const string hex = "0123456789abcdef";
    string key;

    for (int i = 0; i < KEY_SIZE; i++) {
        key += hex[bytes[i] / 16];
        key += hex[bytes[i] % 16];
    }

    return key;
}

void UserService::initializeBalances(int userID) {
    Vector<Lot> lots = database.getLots();

    for (size_t i = 0; i < lots.Size(); i++) {
        database.createBalance({userID, lots[i].lotID, START_BALANCE});
    }
}

string UserService::registerUser(const string &username) {
    if (username.find_first_not_of(" \t\r\n") == string::npos)
        throw invalid_argument("Некорректное имя пользователя");

    for (unsigned char c : username) {
        if (c < 32 || c == 127)
            throw invalid_argument("Недопустимый символ в имени");
    }

    string key = generateKey();
    int userID = database.createUser(username, key);
    initializeBalances(userID);
    return key;
}

bool UserService::authorize(const string &key, User &user) {
    if (key.size() != KEY_SIZE * 2)
        return false;

    if (key.find_first_not_of("0123456789abcdef") != string::npos)
        return false;

    return database.findUserByKey(key, user);
}
