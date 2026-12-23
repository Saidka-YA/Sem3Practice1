#pragma once

#include "../Models/Constants.h"
#include <string>

using namespace std;

capacity parseAmount(const string &value);
string formatAmount(capacity value);
capacity calculateCost(capacity quantity, capacity price);
