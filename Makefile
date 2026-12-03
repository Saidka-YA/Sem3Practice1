CXX = g++
CXXFLAGS = -Wall -Wextra -Werror
SOURCES = main.cpp Configure/Configure.cpp parsing/FileReader.cpp SQL/SQL.cpp SQL/WHERE.cpp SQL/SELECT.cpp SQL/TableStorage.cpp parsing/SQLparser.cpp
HEADERS = Configure/Configure.h SQL/SQL.h SQL/WHERE.h SQL/SELECT.h SQL/TableStorage.h SQL/ColumnNames.h helper/ConsoleApp.hpp parsing/FileReader.h parsing/SQLparser.h struct/Vector.hpp

.PHONY: all clean

all: dbms

dbms: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o dbms

clean:
	rm -f dbms
