CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror
TLS_LIBS = -lssl -lcrypto

DB_DIR = DBMS
NETWORK_DIR = NetworkModule
SERVER_DIR = $(NETWORK_DIR)/Server
CLIENT_DIR = $(NETWORK_DIR)/Client
EXCHANGE_CLIENT_DIR = Exchange/Client
EXCHANGE_SERVER_DIR = Exchange/Server

DB_SOURCES = $(wildcard $(DB_DIR)/Configure/*.cpp $(DB_DIR)/parsing/*.cpp $(DB_DIR)/SQL/*.cpp)
DB_HEADERS = $(wildcard $(DB_DIR)/Configure/*.h $(DB_DIR)/parsing/*.h $(DB_DIR)/SQL/*.h $(DB_DIR)/struct/*.hpp)

SERVER_SOURCES = $(wildcard $(SERVER_DIR)/*.cpp) $(DB_DIR)/QueryService.cpp $(DB_SOURCES)
SERVER_HEADERS = $(wildcard $(SERVER_DIR)/*.h) $(DB_DIR)/QueryService.h $(DB_HEADERS)

CLIENT_SOURCES = $(wildcard $(CLIENT_DIR)/*.cpp)
CLIENT_HEADERS = $(wildcard $(CLIENT_DIR)/*.h $(NETWORK_DIR)/HTTP/*.h)

EXCHANGE_CLIENT_SOURCES = $(wildcard $(EXCHANGE_CLIENT_DIR)/*.cpp) \
                          $(CLIENT_DIR)/TLSConnection.cpp $(CLIENT_DIR)/HttpResponseParser.cpp
EXCHANGE_CLIENT_HEADERS = $(wildcard $(EXCHANGE_CLIENT_DIR)/*.h $(NETWORK_DIR)/HTTP/*.h) \
                          $(CLIENT_DIR)/TLSConnection.h $(CLIENT_DIR)/HttpResponseParser.h

EXCHANGE_SERVER_SOURCES = $(wildcard $(EXCHANGE_SERVER_DIR)/*.cpp $(EXCHANGE_SERVER_DIR)/*/*.cpp) \
                          $(CLIENT_DIR)/TLSConnection.cpp $(CLIENT_DIR)/HttpClient.cpp \
                          $(CLIENT_DIR)/HttpResponseParser.cpp
EXCHANGE_SERVER_HEADERS = $(wildcard $(EXCHANGE_SERVER_DIR)/*.h $(EXCHANGE_SERVER_DIR)/*/*.h) \
                          $(CLIENT_HEADERS) $(DB_DIR)/struct/Vector.hpp

.PHONY: all clean

all: dbms server client exchangeClient ExchangeServer

dbms: $(DB_DIR)/mainDBMS.cpp $(DB_SOURCES) $(DB_HEADERS) $(DB_DIR)/helper/ConsoleApp.hpp Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(DB_DIR)/mainDBMS.cpp $(DB_SOURCES) -o $@ $(LDLIBS)

server: $(SERVER_SOURCES) $(SERVER_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -pthread $(SERVER_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

client: $(CLIENT_SOURCES) $(CLIENT_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(CLIENT_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

exchangeClient: $(EXCHANGE_CLIENT_SOURCES) $(EXCHANGE_CLIENT_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(EXCHANGE_CLIENT_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

ExchangeServer: $(EXCHANGE_SERVER_SOURCES) $(EXCHANGE_SERVER_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -pthread $(EXCHANGE_SERVER_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

clean:
	rm -f dbms server client exchangeClient ExchangeServer
