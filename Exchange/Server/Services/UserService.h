#pragma once

#include "../Database/DatabaseClient.h"
#include "../Models/Models.h"
#include "../Models/Constants.h"
#include <string>

using namespace std;

class UserService {
  private:
    DatabaseClient &database;

    string generateKey();
    void initializeBalances(int userID);

  public:
    explicit UserService(DatabaseClient &database);

    string registerUser(const string &username);
    bool authorize(const string &key, User &user);
};
