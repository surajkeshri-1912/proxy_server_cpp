#pragma once
#include <string>
#include <unordered_map>

struct HTTPRequest {
    std::string method;
    std::string url;
    std::string path;
    std::string version;
    std::string host;
    std::unordered_map<std::string, std::string> headers;
};

class HTTPParser {
public:
    static bool parse(const std::string &raw, HTTPRequest &req);
    static std::string rebuildRequest(const HTTPRequest &req);
};
