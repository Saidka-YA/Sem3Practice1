#pragma once

#include <string>
#include <ostream>

using namespace std;

inline void WriteCSVField(ostream& output, const string& field) {
    const bool quote = field.empty() ||
                       field.find_first_of(",\"") != string::npos;

    if (quote) {
        output << '"';
    }

    for (char ch : field) {
        if (ch == '"') {
            output << '"';
        }

        output << ch;
    }

    if (quote) {
        output << '"';
    }
}
