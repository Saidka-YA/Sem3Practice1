
#include "../SQL/SQL.h"
#include "../Configure/Configure.h"
#include "../parsing/FileReader.h"
#include "../parsing/SQLparser.h"

#include <exception>

#pragma once

class ConsoleApp {
public:
    int run(const string& pathToShema) {
        ConfigureBD config;
        try {
            if (!config.createDirectories(pathToShema)) {
                throw runtime_error ("Не удалось подготовить БД: " + pathToShema);
            }
        } catch (const std::exception& error) {
            cerr << error.what() << endl;
            return 1;
        }

        SQLcommands sql(config);
        SQLParser parser(sql);

        string input;
        while (true) {
            cout << ">DB ";
            if (!getline(cin, input)) {
                break;
            }
            if (input == "exit") {
                break;
            }

            if (input.empty() || input.find_first_not_of(" \t\r\n") == string::npos){
                continue;
            }

            try {
                if (!parser.execute(input, std::cout)) {
                    cerr << "<DB ERROR: failed query: " << input << endl;
                }
            } catch (const std::exception& error) {
                cerr << "<DB " << error.what() << endl;
            }
        }

        return 0;
    }
};
