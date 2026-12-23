#pragma once

#include <map>
#include <string>

using namespace std;

struct HttpRequest {
	string method;
	string path;
	string body;

	map<string, string> headers;
};