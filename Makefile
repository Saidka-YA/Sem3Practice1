CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror
TLS_LIBS = -lssl -lcrypto

DB_DIR = DBMS
NETWORK_DIR = $(DB_DIR)/NetworkModule
SERVER_DIR = $(NETWORK_DIR)/ServerSide
CLIENT_DIR = $(NETWORK_DIR)/ClientModule

DB_SOURCES = $(wildcard $(DB_DIR)/Configure/*.cpp $(DB_DIR)/parsing/*.cpp $(DB_DIR)/SQL/*.cpp)
DB_HEADERS = $(wildcard $(DB_DIR)/Configure/*.h $(DB_DIR)/parsing/*.h $(DB_DIR)/SQL/*.h $(DB_DIR)/struct/*.hpp)

SERVER_SOURCES = $(wildcard $(SERVER_DIR)/*.cpp) $(NETWORK_DIR)/QueryService.cpp $(DB_SOURCES)
SERVER_HEADERS = $(wildcard $(SERVER_DIR)/*.h) $(NETWORK_DIR)/QueryService.h $(DB_HEADERS)

CLIENT_SOURCES = $(wildcard $(CLIENT_DIR)/*.cpp)
CLIENT_HEADERS = $(wildcard $(CLIENT_DIR)/*.h)

.PHONY: all clean

all: dbms server client

dbms: $(DB_DIR)/mainDBMS.cpp $(DB_SOURCES) $(DB_HEADERS) $(DB_DIR)/helper/ConsoleApp.hpp Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(DB_DIR)/mainDBMS.cpp $(DB_SOURCES) -o $@ $(LDLIBS)

server: $(SERVER_SOURCES) $(SERVER_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) -pthread $(SERVER_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

client: $(CLIENT_SOURCES) $(CLIENT_HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(CLIENT_SOURCES) -o $@ $(LDLIBS) $(TLS_LIBS)

clean:
	rm -f dbms server client
