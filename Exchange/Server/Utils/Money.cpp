#include "Money.h"
#include <stdexcept>

capacity parseAmount(const string &value) {
    if (value.empty())
        throw invalid_argument("Пустое значение");

    size_t dot = value.find('.');
    string integerPart = value.substr(0, dot);
    string fractionalPart;

    if (dot != string::npos) {
        fractionalPart = value.substr(dot + 1);
        if (fractionalPart.empty())
            throw invalid_argument("Отсутствует дробная часть");
    }

    if (integerPart.empty())
        throw invalid_argument("Отсутствует целая часть");

    if (fractionalPart.size() > DECIMAL_PLACES)
        throw invalid_argument("Максимум " + to_string(DECIMAL_PLACES) +
                               " знаков после точки");

    if (integerPart.find_first_not_of("0123456789") != string::npos ||
        fractionalPart.find_first_not_of("0123456789") != string::npos)
        throw invalid_argument("Некорректное число");

    while (fractionalPart.size() < DECIMAL_PLACES)
        fractionalPart += '0';

    return stoll(integerPart + fractionalPart);
}

string formatAmount(capacity value) {
    if (value < 0)
        throw invalid_argument("Отрицательная сумма");

    capacity integerPart = value / PRECISION;
    capacity fractionalPart = value % PRECISION;
    string result = to_string(integerPart);

    if (fractionalPart == 0)
        return result;

    string fraction = to_string(fractionalPart);
    while (fraction.size() < DECIMAL_PLACES)
        fraction = "0" + fraction;

    while (fraction.back() == '0')
        fraction.pop_back();

    return result + "." + fraction;
}

capacity calculateCost(capacity quantity, capacity price) {
    if (quantity <= 0 || price <= 0)
        throw invalid_argument("Цена и количество должны быть положительными");

    // Расширяем тип до умножения, чтобы избежать переполнения int64_t.
    __int128 cost = quantity;
    cost *= price;
    cost /= PRECISION;

    if (cost > INT64_MAX)
        throw overflow_error("Слишком большая стоимость сделки");

    if (cost == 0)
        throw invalid_argument("Слишком маленькая стоимость сделки");

    return cost;
}
