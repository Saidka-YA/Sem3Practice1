CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror
TLS_LIBS = -lssl -lcrypto

DB_SOURCES = Configure/Configure.cpp parsing/FileReader.cpp parsing/SQLparser.cpp \
             SQL/SQL.cpp SQL/WHERE.cpp SQL/SELECT.cpp SQL/TableStorage.cpp
DB_HEADERS = $(wildcard Configure/*.h parsing/*.h SQL/*.h struct/*.hpp)

SERVER_DIR = NetworkModule/ServerSide
SERVER_SOURCES = $(SERVER_DIR)/server.cpp $(SERVER_DIR)/TcpServer.cpp \
                 $(SERVER_DIR)/ClientSession.cpp $(SERVER_DIR)/HTTPrequestParse.cpp \
                 NetworkModule/QueryService.cpp $(DB_SOURCES)
SERVER_HEADERS = $(wildcard $(SERVER_DIR)/*.h) NetworkModule/QueryService.h $(DB_HEADERS)

CLIENT_DIR = NetworkModule/ClientModule
CLIENT_SOURCES = $(CLIENT_DIR)/Client.cpp $(CLIENT_DIR)/HttpClient.cpp \
                 $(CLIENT_DIR)/TLSConnection.cpp
CLIENT_HEADERS = $(wildcard $(CLIENT_DIR)/*.h)

.PHONY: all clean

all: dbms server client

dbms: main.cpp $(DB_SOURCES) $(DB_HEADERS) helper/ConsoleApp.hpp Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) main.cpp $(DB_SOURCES) -o $@ $(LDLIBS)

server: $(SERVER_SOURCES) $(SERVER_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -pthread $(SERVER_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

client: $(CLIENT_SOURCES) $(CLIENT_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(CLIENT_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

clean:
	rm -f dbms server client
